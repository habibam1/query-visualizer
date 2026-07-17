#pragma once
#include <Plans/LogicalPlan.hpp>
#include <Serialization/QueryPlanSerializationUtil.hpp>
#include <google/protobuf/util/json_util.h>
#include <rfl/json/write.hpp>
#include <fstream>
#include <string>

namespace NES
{

inline void writePlan(const LogicalPlan& plan, const std::string& phase)
{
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

}