#include "SceneExporter.h"
#include "Core/ClassDB.h"

namespace bl
{


SceneExporter::SceneExporter()
{
}

SceneExporter::~SceneExporter()
{
}

nlohmann::json SceneExporter::Export(Node* root)
{
    nlohmann::json packedData;
    nlohmann::json& nodes = packedData["nodes"];

    // Export all nodes to the json file.
    std::unordered_set<Node*> visited;
    std::stack<std::pair<size_t, Node*>> stack;
    stack.push(std::make_pair(0, root));

    while (!stack.empty())
    {
        std::pair<size_t, Node*> current = stack.top();
        stack.pop();

        auto node = current.second;

        if (!visited.contains(node)) {

            nodes.push_back(node->Pack());

            if (node != root)
                nodes.back()["parentIndex"] = current.first;

            visited.insert(node);
        }

        size_t parentIndex = nodes.size() - 1;

        const auto& children = node->GetVecChildren();
        for (auto& child : children) {
            stack.push(std::make_pair(parentIndex, child.get()));
        }
    }

    return packedData;
}


} // namespace bl