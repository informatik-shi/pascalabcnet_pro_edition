#pragma once
#include "abc/graph_command.hpp"
#include <string_view>

namespace abc {
struct GraphABCWindowAction {
    std::string_view name, builtin;
    GraphCommand::Kind kind;
};

inline constexpr GraphABCWindowAction graphabc_window_actions[]{
    {"lockdrawing","$graphabc_lock",GraphCommand::Kind::lock_drawing},
    {"unlockdrawing","$graphabc_unlock",GraphCommand::Kind::unlock_drawing},
    {"redraw","$graphabc_redraw",GraphCommand::Kind::redraw},
    {"fullredraw","$graphabc_full_redraw",GraphCommand::Kind::full_redraw},
    {"centerwindow","$graphabc_center_window",GraphCommand::Kind::center_window},
};

inline const GraphABCWindowAction* graphabc_window_action(std::string_view name){
    for(const auto& action:graphabc_window_actions)
        if(name==action.name)return &action;
    return nullptr;
}
}
