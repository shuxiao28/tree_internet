#pragma once

#include "graph.hpp"

#include <string>

namespace mstlab {

// 文本格式：
//   n m
//   u v weight
//   ...
// 支持以 # 开头的注释和空行。
bool parseGraphText(const std::string& text, Graph& graph, std::string* error = nullptr);

std::string serializeGraphText(const Graph& graph);

bool loadGraphFromTextFile(
    const std::string& path, Graph& graph, std::string* error = nullptr);

bool saveGraphToTextFile(
    const std::string& path, const Graph& graph, std::string* error = nullptr);

}  // namespace mstlab
