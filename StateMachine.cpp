#include "StateMachine.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// State implementation

State::State(const std::string& name, StateMachine* machine, State* parent)
    : name(name), machine(machine), parent(parent), active(false),
      historyType(NO_HISTORY), lastActiveChild(nullptr) {}

void State::addChild(State* child) {
    children.push_back(child);
}

State* State::getChild(const std::string& name) const {
    for (State* child : children) {
        if (child->getName() == name) {
            return child;
        }
    }
    return nullptr;
}

void State::addTransition(const std::string& event, State* target, std::function<bool()> guard) {
    transitions[event] = target;
    if (guard) {
        guards[event] = guard;
    } else {
        guards[event] = []() { return true; };
    }
}

State* State::getTransitionTarget(const std::string& event) const {
    auto it = transitions.find(event);
    if (it != transitions.end()) {
        return it->second;
    }
    return nullptr;
}

bool State::isGuardSatisfied(const std::string& event) const {
    auto it = guards.find(event);
    if (it != guards.end()) {
        return it->second();
    }
    return false;
}

void State::enter() {
    if (entryAction) {
        entryAction();
    }
    active = true;
}

void State::exit() {
    if (exitAction) {
        exitAction();
    }
    active = false;
}

void State::activate() {
    // 递归激活父状态
    if (parent && !parent->isActive()) {
        parent->activate();
    }
    
    // 进入当前状态
    enter();
    
    // 如果有历史状态，恢复历史
    if (historyType != NO_HISTORY && lastActiveChild) {
        machine->restoreHistory(lastActiveChild);
    }
}

void State::deactivate() {
    // 退出当前状态
    exit();
    
    // 保存当前活跃的子状态作为历史
    if (historyType != NO_HISTORY) {
        for (State* child : children) {
            if (child->isActive()) {
                lastActiveChild = child;
                break;
            }
        }
    }
    
    // 递归停用子状态
    for (State* child : children) {
        if (child->isActive()) {
            child->deactivate();
        }
    }
}

// StateMachine implementation

StateMachine::StateMachine() : rootState(nullptr), currentState(nullptr) {}

StateMachine::~StateMachine() {
    // 递归删除所有状态
    auto deleteState = [](State* state) {
        std::function<void(State*)> recursiveDelete = [&](State* s) {
            for (State* child : s->getChildren()) {
                recursiveDelete(child);
            }
            delete s;
        };
        recursiveDelete(state);
    };
    
    if (rootState) {
        deleteState(rootState);
    }
}

void StateMachine::loadFromJson(const std::string& jsonPath) {
    // 读取JSON文件
    std::ifstream file(jsonPath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + jsonPath);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string jsonContent = buffer.str();
    file.close();
    
    // 解析JSON
    JsonValue json = JsonParser::parse(jsonContent);
    
    // 创建根状态
    rootState = createStateFromJson(json["root"]);
    
    // 设置初始状态
    if (json.hasKey("initialState")) {
        std::string initialStateName = json["initialState"].asString();
        State* initialState = getState(initialStateName);
        if (!initialState) {
            throw std::runtime_error("Initial state not found: " + initialStateName);
        }
        setCurrentState(initialState);
    } else {
        setCurrentState(rootState);
    }
}

State* StateMachine::createStateFromJson(const JsonValue& json, State* parent) {
    std::string name = json["name"].asString();
    State* state = new State(name, this, parent);
    
    // 添加到状态机
    addState(state);
    
    // 设置历史类型
    if (json.hasKey("history")) {
        std::string historyStr = json["history"].asString();
        if (historyStr == "shallow") {
            state->setHistoryType(State::SHALLOW_HISTORY);
        } else if (historyStr == "deep") {
            state->setHistoryType(State::DEEP_HISTORY);
        }
    }
    
    // 设置动作
    if (json.hasKey("entry")) {
        std::string actionName = json["entry"].asString();
        auto action = getAction(actionName);
        if (action) {
            state->setEntryAction(action);
        }
    }
    
    if (json.hasKey("exit")) {
        std::string actionName = json["exit"].asString();
        auto action = getAction(actionName);
        if (action) {
            state->setExitAction(action);
        }
    }
    
    // 设置转移
    if (json.hasKey("transitions")) {
        JsonValue transitionsJson = json["transitions"];
        for (size_t i = 0; i < transitionsJson.size(); i++) {
            JsonValue transitionJson = transitionsJson[i];
            std::string event = transitionJson["event"].asString();
            std::string targetName = transitionJson["target"].asString();
            
            // 暂时存储转移信息，等所有状态创建完成后再连接
            // 这里先记录名称，后面统一处理
        }
    }
    
    // 创建子状态
    if (json.hasKey("children")) {
        JsonValue childrenJson = json["children"];
        for (size_t i = 0; i < childrenJson.size(); i++) {
            State* child = createStateFromJson(childrenJson[i], state);
            state->addChild(child);
        }
    }
    
    return state;
}

void StateMachine::transition(const std::string& event) {
    if (!currentState) {
        return;
    }
    
    // 查找可用的转移
    State* target = nullptr;
    State* current = currentState;
    
    // 从当前状态向上查找转移
    while (current && !target) {
        if (current->getTransitionTarget(event) && current->isGuardSatisfied(event)) {
            target = current->getTransitionTarget(event);
        } else {
            current = current->getParent();
        }
    }
    
    if (!target) {
        return; // 没有找到可用的转移
    }
    
    // 停用当前状态层次
    deactivateStateHierarchy(currentState);
    
    // 激活目标状态层次
    activateStateHierarchy(target);
    
    // 更新当前状态
    currentState = target;
    
    // 确保当前状态是最底层的活跃状态
    while (true) {
        bool hasActiveChild = false;
        for (State* child : currentState->getChildren()) {
            if (child->isActive()) {
                currentState = child;
                hasActiveChild = true;
                break;
            }
        }
        if (!hasActiveChild) {
            break;
        }
    }
}

void StateMachine::update() {
    if (currentState) {
        currentState->update();
    }
}

void StateMachine::reset() {
    if (currentState) {
        deactivateStateHierarchy(currentState);
    }
    if (rootState) {
        activateStateHierarchy(rootState);
        currentState = rootState;
    }
}

State* StateMachine::getState(const std::string& name) const {
    auto it = states.find(name);
    if (it != states.end()) {
        return it->second;
    }
    return nullptr;
}

void StateMachine::addState(State* state) {
    states[state->getName()] = state;
}

void StateMachine::setCurrentState(State* state) {
    if (currentState) {
        deactivateStateHierarchy(currentState);
    }
    activateStateHierarchy(state);
    currentState = state;
}

void StateMachine::registerAction(const std::string& name, std::function<void()> action) {
    actions[name] = action;
}

void StateMachine::registerGuard(const std::string& name, std::function<bool()> guard) {
    guards[name] = guard;
}

std::function<void()> StateMachine::getAction(const std::string& name) const {
    auto it = actions.find(name);
    if (it != actions.end()) {
        return it->second;
    }
    return nullptr;
}

std::function<bool()> StateMachine::getGuard(const std::string& name) const {
    auto it = guards.find(name);
    if (it != guards.end()) {
        return it->second;
    }
    return nullptr;
}

void StateMachine::activateStateHierarchy(State* state) {
    state->activate();
}

void StateMachine::deactivateStateHierarchy(State* state) {
    state->deactivate();
}

void StateMachine::restoreHistory(State* state) {
    if (!state) {
        return;
    }
    
    // 激活历史状态
    activateStateHierarchy(state);
    
    // 如果是深历史，递归恢复子状态的历史
    if (state->getParent() && state->getParent()->getHistoryType() == State::DEEP_HISTORY) {
        State* child = state->getLastActiveChild();
        while (child) {
            activateStateHierarchy(child);
            child = child->getLastActiveChild();
        }
    }
}
