/*
    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        https://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include <QueryOptimizer.hpp>
#include <Plans/LogicalPlan.hpp>
#include <DistributedLogicalPlan.hpp>
#include <Serialization/QueryPlanSerializationUtil.hpp>
#include <google/protobuf/util/json_util.h>
#include <iostream>
#include <fstream>
#include <string>
#include <rfl/json/write.hpp>
#include <chrono>
#include <PlanWriter.hpp>
#include <SerializableQueryPlan.pb.h>

namespace NES
{

DistributedLogicalPlan QueryOptimizer::optimize(LogicalPlan plan) const
{
    auto t1 = std::chrono::high_resolution_clock::now();
    plan = semanticAnalyzer.analyse(plan);
    auto t2 = std::chrono::high_resolution_clock::now();
    writePlan(plan, "AFTER_SEMANTIC_ANALYZER");
    auto semanticMs = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

    auto t3 = std::chrono::high_resolution_clock::now();
    plan = ruleBasedOptimization.optimize(plan);
    auto t4 = std::chrono::high_resolution_clock::now();
    writePlan(plan, "AFTER_RULE_BASED_OPTIMIZER");
    auto ruleMs = std::chrono::duration_cast<std::chrono::microseconds>(t4 - t3).count();

    auto t5 = std::chrono::high_resolution_clock::now();
    auto distributedPlan = operatorPlacement.place(plan);
    auto t6 = std::chrono::high_resolution_clock::now();
    writePlan(distributedPlan.getGlobalPlan(), "AFTER_OPERATOR_PLACEMENT");
    auto placementMs = std::chrono::duration_cast<std::chrono::microseconds>(t6 - t5).count();

    std::ofstream runtimeFile("runtimes.json");
    runtimeFile << "{\n";
    runtimeFile << "\"AFTER_SEMANTIC_ANALYZER_us\": " << semanticMs << ",\n";
    runtimeFile << "\"AFTER_RULE_BASED_OPTIMIZER_us\": " << ruleMs << ",\n";
    runtimeFile << "\"AFTER_OPERATOR_PLACEMENT_us\": " << placementMs << "\n";
    runtimeFile << "}\n";
    runtimeFile.close();

    std::ofstream historyFile("runtimes_history.json", std::ios::app);
    historyFile << "{\"AFTER_SEMANTIC_ANALYZER_us\":" << semanticMs
                << ",\"AFTER_RULE_BASED_OPTIMIZER_us\":" << ruleMs
                << ",\"AFTER_OPERATOR_PLACEMENT_us\":" << placementMs << "}\n";
    historyFile.close();

    auto reinjectedPlan = optimizeFrom("/home/habibamaher/projects/nebulastream/AFTER_SEMANTIC_ANALYZER_STRUCTURED.json", "AFTER_SEMANTIC_ANALYZER");

    return distributedPlan;
}

DistributedLogicalPlan QueryOptimizer::optimizeFrom(const std::string& jsonFilePath, const std::string& startPhase) const
{
    std::ifstream file(jsonFilePath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + jsonFilePath);
    }
    std::string jsonStr((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    SerializableQueryPlan serializedPlan;
    auto status = google::protobuf::util::JsonStringToMessage(jsonStr, &serializedPlan);
    if (!status.ok()) {
        throw std::runtime_error("Failed to parse JSON: " + status.ToString());
    }

    // Deserialize to LogicalPlan
    LogicalPlan plan = QueryPlanSerializationUtil::deserializeQueryPlan(serializedPlan);

    std::cout << "=== REINJECTING FROM: " << startPhase << " ===\n";
    std::cout << explain(plan, ExplainVerbosity::Short) << "\n";

    // Run only the phases after the start phase
    if (startPhase == "AFTER_SEMANTIC_ANALYZER" || startPhase == "BEFORE_RULES") {
        plan = ruleBasedOptimization.optimize(plan);
        writePlan(plan, "REINJECTED_AFTER_RULE_BASED_OPTIMIZER");
    }

    auto distributedPlan = operatorPlacement.place(plan);
    writePlan(distributedPlan.getGlobalPlan(), "REINJECTED_AFTER_OPERATOR_PLACEMENT");

    return distributedPlan;
}


}