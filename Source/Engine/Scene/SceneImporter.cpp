#include "SceneImporter.h"
#include "Core/ClassDB.h"

namespace bl
{

SceneImporter::SceneImporter()
{
}

SceneImporter::~SceneImporter()
{
}

std::unique_ptr<Node> SceneImporter::BuildScene(const nlohmann::json& scene)
{
    try {
        const nlohmann::json& nodes = scene["nodes"];

        if (!nodes.is_array()) {
            Print::Error("Cannot build node tree, nodes is not a json array!");
            return {};
        }

        std::unique_ptr<Node> root;
        std::vector<Node*> builtNodes;

        for (const nlohmann::json& node : nodes) {


            // Ensure node class is real and we can create it.
            if (!node.is_object()) {
                Print::Warn("Node must be an object.");
                continue;
            }

            if (!(node.contains("class") && node["class"].is_string() &&
                node.contains("name") && node["name"].is_string())){
                Print::Warn("Node must contain a class and, name.");
                continue;
            }

            std::string nodeName = node["name"].get<std::string>();
            std::string nodeClassName = node["class"].get<std::string>();

            ClassData* classData = ClassDB::Get()->FindClass(nodeClassName);

            if (!classData) {
                Print::Warn("Node class does not exist.");
                continue;
            }

            if (!classData->IsChildOf("Node")) {
                Print::Warn("Node class is not derived of Node.");
                continue;
            }

            // Create instance of node and fill it's properties.
            Node* inst = classData->Instantiate()->As<Node>();



            if (node.contains("properties") && node["properties"].is_object()) {
                for (auto& [name, value] : node["properties"].items()) {

                    // Convert the value to a variant.
                    Variant v = {};
                    nlohmann::from_json(value, v);

                    // Set properties
                    inst->Set(name, v);
                }
            }

            // Set the nodes parent.
            if (node.contains("parentIndex") && node["parentIndex"].is_number_integer()) {
                size_t parentIndex = node["parentIndex"].get<size_t>();

                if (builtNodes.size() - 1 >= parentIndex) {
                    inst->SetParent(builtNodes[parentIndex]);
                }
            }

            if (builtNodes.size() == 0) {
                root = std::unique_ptr<Node>(inst);
            }
            builtNodes.push_back(inst);
        }

        return std::move(root);

    } catch (const nlohmann::json::exception& e) {
        Print::Error("Invalid json when parsing scene import: {}", e.what());
        return nullptr;
    }

    return nullptr;
}

} // namespace bl