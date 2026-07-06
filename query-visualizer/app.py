from flask import Flask, render_template, jsonify
import json
import os

app = Flask(__name__)

JSON_DIR = "/home/habibamaher/projects/nebulastream"

PHASES = [
    "AFTER_SEMANTIC_ANALYZER",
    "AFTER_RULE_BASED_OPTIMIZER",
    "AFTER_OPERATOR_PLACEMENT"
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

if __name__ == '__main__':
    app.run(debug=True)