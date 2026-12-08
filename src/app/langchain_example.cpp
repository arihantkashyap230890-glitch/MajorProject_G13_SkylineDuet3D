// Example usage of LangChain::Client
// Demonstrates async POST and GET without blocking the main game loop

#include "langchain_client.h"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

int main() {
    LangChain::Client client("http://localhost:5000");

    // Example: Request NPC dialogue
    std::string npcPayload = R"({
        "npc_id": "npc_example",
        "npc_name": "Marcus",
        "npc_type": "pedestrian",
        "npc_personality": "street_wise",
        "player_action": "talked_to",
        "context": "downtown_streets",
        "player_reputation": 0.1
    })";

    client.postJsonAsync("/api/npc/dialogue", npcPayload, [](bool success, const std::string &resp) {
        if (success) {
            std::cout << "NPC Dialogue response: " << resp << std::endl;
        } else {
            std::cout << "NPC Dialogue request failed" << std::endl;
        }
    });

    // Example: Poll game context (GET)
    client.getAsync("/api/game/context", [](bool success, const std::string &resp) {
        if (success) {
            std::cout << "Game context: " << resp << std::endl;
        } else {
            std::cout << "Failed to get game context" << std::endl;
        }
    });

    // Keep main thread alive briefly to let callbacks run (demo only)
    std::this_thread::sleep_for(std::chrono::seconds(3));

    std::cout << "Example complete." << std::endl;
    return 0;
}
