from flask import Flask, render_template, jsonify
import json
import os
import subprocess

app = Flask(__name__)

JSON_DIR = "/home/habibamaher/projects/nebulastream"

PHASES = [
    "AFTER_SEMANTIC_ANALYZER",
    "BEFORE_RULES",
    "AFTER_RULE_1",
    "AFTER_RULE_2",
    "AFTER_RULE_3",
    "AFTER_RULE_4",
    "AFTER_OPERATOR_PLACEMENT",
    "REINJECTED_AFTER_RULE_BASED_OPTIMIZER",
    "REINJECTED_AFTER_OPERATOR_PLACEMENT"
]

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/api/plans')
def get_plans():
    plans = []
    for phase in PHASES:
        ascii_file = os.path.join(JSON_DIR, f"{phase}_ASCII.json")
        structured_file = os.path.join(JSON_DIR, f"{phase}_STRUCTURED.json")
        
        entry = {"phase": phase}
        
        if os.path.exists(ascii_file):
            with open(ascii_file, 'r') as f:
                data = json.load(f)
                entry['ascii'] = data.get(phase, "")
        
        if os.path.exists(structured_file):
            with open(structured_file, 'r') as f:
                entry['structured'] = json.load(f)
        
        plans.append(entry)
    
    return jsonify(plans)

@app.route('/api/runtimes')
def get_runtimes():
    runtime_file = os.path.join(JSON_DIR, "runtimes.json")
    if os.path.exists(runtime_file):
        with open(runtime_file, 'r') as f:
            return jsonify(json.load(f))
    return jsonify({})

@app.route('/api/runtimes/history')
def get_runtime_history():
    history_file = os.path.join(JSON_DIR, "runtimes_history.json")
    if not os.path.exists(history_file):
        return jsonify({})
    
    runs = []
    with open(history_file, 'r') as f:
        for line in f:
            line = line.strip()
            if line:
                runs.append(json.loads(line))
    
    if not runs:
        return jsonify({})
    
    phases = ["AFTER_SEMANTIC_ANALYZER_us", "AFTER_RULE_BASED_OPTIMIZER_us", "AFTER_OPERATOR_PLACEMENT_us"]
    stats = {}
    for phase in phases:
        values = [r[phase] for r in runs if phase in r]
        if values:
            stats[phase] = {
                "min": min(values),
                "max": max(values),
                "avg": round(sum(values) / len(values))
            }
    
    return jsonify(stats)
@app.route('/api/run-systest', methods=['POST'])
def run_systest():
    try:
        result = subprocess.run(
            ['cmake-build-debug/nes-systests/systest/systest', 
             '-t', 'nes-systests/operator/join/JoinMultipleStreams.test:1'],
            cwd='/home/habibamaher/projects/nebulastream',
            capture_output=True,
            text=True,
            timeout=60
        )
        if result.returncode == 0:
            return jsonify({'status': 'success', 'output': result.stdout})
        else:
            return jsonify({'status': 'error', 'output': result.stderr})
    except Exception as e:
        return jsonify({'status': 'error', 'output': str(e)})

if __name__ == '__main__':
    app.run(debug=True)