#include "graph_io.hpp"

#include <exception>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace mstlab {

namespace {

void setError(std::string* error, const std::string& message) {
    if (error != nullptr) {
        *error = message;
    }
}

std::string readFile(const std::string& path, bool& ok) {
    std::ifstream input(path);
    if (!input) {
        ok = false;
        return {};
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    ok = true;
    return buffer.str();
}

}  // namespace

bool parseGraphText(
    const std::string& text, Graph& graph, std::string* error) {
    std::ostringstream filtered;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        filtered << line << '\n';
    }

    std::istringstream input(filtered.str());
    long long n = 0;
    long long m = 0;
    if (!(input >> n >> m)) {
        setError(error, "无法读取第一行的顶点数和边数");
        return false;
    }
    if (n < 1 || n > std::numeric_limits<int>::max()) {
        setError(error, "顶点数不合法");
        return false;
    }
    if (m < 0 || m > std::numeric_limits<int>::max()) {
        setError(error, "边数不合法");
        return false;
    }

    // 头部可以带可选的 coords 标记：n m coords，随后是 n 行 "x y"。
    // 为了兼容旧的 "n m" 文件，这里对首条边的 u 做一次前瞻。
    std::string nextToken;
    bool hasToken = static_cast<bool>(input >> nextToken);
    bool hasCoords = false;
    if (hasToken && nextToken == "coords") {
        hasCoords = true;
        hasToken = false;
    }

    Graph result(static_cast<int>(n));
    if (hasCoords) {
        for (long long i = 0; i < n; ++i) {
            double x = 0.0;
            double y = 0.0;
            if (!(input >> x >> y)) {
                setError(
                    error,
                    "第 " + std::to_string(i + 1) + " 个顶点的坐标不完整");
                return false;
            }
            result.setVertexPosition(static_cast<int>(i), x, y);
        }
    }

    for (long long i = 0; i < m; ++i) {
        long long u = 0;
        long long v = 0;
        long long w = 0;
        bool readOk = false;
        if (i == 0 && hasToken) {
            try {
                u = std::stoll(nextToken);
                readOk = static_cast<bool>(input >> v >> w);
            } catch (const std::exception&) {
                readOk = false;
            }
        } else {
            readOk = static_cast<bool>(input >> u >> v >> w);
        }
        if (!readOk) {
            setError(
                error,
                "第 " + std::to_string(i + 1) + " 条边数据不完整");
            return false;
        }
        if (u < 0 || u >= n || v < 0 || v >= n) {
            setError(
                error,
                "第 " + std::to_string(i + 1) + " 条边的顶点编号越界");
            return false;
        }
        try {
            result.addEdge(
                static_cast<int>(u), static_cast<int>(v), w);
        } catch (const std::invalid_argument& exception) {
            setError(
                error,
                "第 " + std::to_string(i + 1) + " 条边无效：" +
                    exception.what());
            return false;
        }
    }

    if (m == 0 && hasToken) {
        setError(error, "边数为 0，但文件末尾仍有多余数据");
        return false;
    }

    graph = std::move(result);
    return true;
}

std::string serializeGraphText(const Graph& graph) {
    std::ostringstream output;
    output << std::setprecision(10);
    output << graph.vertexCount() << ' ' << graph.edgeCount();
    if (graph.hasVertexPositions()) {
        output << " coords";
    }
    output << '\n';
    if (graph.hasVertexPositions()) {
        for (const Graph::VertexPosition& position : graph.vertexPositions()) {
            output << position.x << ' ' << position.y << '\n';
        }
    }
    for (const Graph::Edge& edge : graph.edges()) {
        output << edge.u << ' ' << edge.v << ' ' << edge.weight << '\n';
    }
    return output.str();
}

bool loadGraphFromTextFile(
    const std::string& path, Graph& graph, std::string* error) {
    bool ok = false;
    const std::string text = readFile(path, ok);
    if (!ok) {
        setError(error, "无法打开文件：" + path);
        return false;
    }
    return parseGraphText(text, graph, error);
}

bool saveGraphToTextFile(
    const std::string& path, const Graph& graph, std::string* error) {
    std::ofstream output(path);
    if (!output) {
        setError(error, "无法写入文件：" + path);
        return false;
    }
    output << serializeGraphText(graph);
    if (!output) {
        setError(error, "写入文件失败：" + path);
        return false;
    }
    return true;
}

}  // namespace mstlab
