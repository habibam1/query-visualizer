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

namespace NES
{

static void writePlan(const LogicalPlan& plan, const std::string& phase){
    std::string asciiFile = phase + "_ASCII.json";
    std::ofstream os(asciiFile);
    if(!os.is_open()){
        std::cerr << "Error: Could not open file: " << asciiFile << "\n";
    } else {
        os << "{\n" << "\"" << phase << "\": " << rfl::json::write(explain(plan, ExplainVerbosity::Short)) << "\n" << "}";
        os.close();
    }

    std::string structuredFile = phase + "_STRUCTURED.json";
    std::ofstream os2(structuredFile);
    if(!os2.is_open()){
        std::cerr << "Error: Could not open file: " << structuredFile << "\n";
    } else {
        auto serialized = QueryPlanSerializationUtil::serializeQueryPlan(plan);
        std::string json;
        auto status = google::protobuf::util::MessageToJsonString(serialized, &json);
        os2 << json;
        os2.close();
    }
}

DistributedLogicalPlan QueryOptimizer::optimize(LogicalPlan plan) const
{
    std::ofstream runtimeFile("runtimes.json");
    runtimeFile << "{\n";

    auto t1 = std::chrono::high_resolution_clock::now();
    plan = semanticAnalyzer.analyse(plan);
    auto t2 = std::chrono::high_resolution_clock::now();
    writePlan(plan, "AFTER_SEMANTIC_ANALYZER");
    auto semanticMs = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
    runtimeFile << "\"AFTER_SEMANTIC_ANALYZER_us\": " << semanticMs << ",\n";
    auto t3 = std::chrono::high_resolution_clock::now();
    plan = ruleBasedOptimization.optimize(plan);
    auto t4 = std::chrono::high_resolution_clock::now();
    writePlan(plan, "AFTER_RULE_BASED_OPTIMIZER");
    auto ruleMs = std::chrono::duration_cast<std::chrono::microseconds>(t4 - t3).count();

    runtimeFile << "\"AFTER_RULE_BASED_OPTIMIZER_us\": " << ruleMs << ",\n";

    auto t5 = std::chrono::high_resolution_clock::now();
    auto distributedPlan = operatorPlacement.place(plan);
    auto t6 = std::chrono::high_resolution_clock::now();
    writePlan(distributedPlan.getGlobalPlan(), "AFTER_OPERATOR_PLACEMENT");
    auto placementMs = std::chrono::duration_cast<std::chrono::microseconds>(t6 - t5).count();
    runtimeFile << "\"AFTER_OPERATOR_PLACEMENT_us\": " << placementMs << "\n";

    runtimeFile << "}\n";
    runtimeFile.close();

    return distributedPlan;
}
}