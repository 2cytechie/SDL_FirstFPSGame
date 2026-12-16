#pragma once

#include "state_node.h"
#include <string>
#include <unordered_map>

extern const bool DEBUG;

template <typename T>
class StateMachine {
public:
    StateMachine() = default;
    ~StateMachine() {
        for (auto& state : state_pool) {
            delete state.second;
        }
    }

    void on_update(float delta) {
        if (!current_state) return;

        if (need_init) {
            current_state->on_enter(owner);
            need_init = false;
        }
        current_state->on_update(owner, delta);
    }

    void set_entry(const std::string& id) {
        current_state = state_pool[id];
    }

    void switch_state(const std::string& id) {
        //if (DEBUG) {
        //    std::string debug = id;
        //    SDL_Log((owner->get_name() + "    current_state:    " + debug).c_str());
        //}

        if (current_state) current_state->on_exit(owner);
        current_state = state_pool[id];
        if (current_state) current_state->on_enter(owner);
    }

    void register_state(T* owner, const std::string& id, StateNode<T>* state_node) {
        this->owner = owner;
        auto it = state_pool.find(id);
        if (it != state_pool.end() && it->second != state_node) {
            delete it->second;
        }
        state_pool[id] = state_node;
    }

private:
    T* owner = nullptr;
    bool need_init = true;
    StateNode<T>* current_state = nullptr;
    std::unordered_map<std::string, StateNode<T>*> state_pool;
};