#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <memory>
#include <stdexcept>
#include "JsonParser.h"

class StateMachine;

class State {
public:
    enum HistoryType {
        NO_HISTORY,
        SHALLOW_HISTORY,
        DEEP_HISTORY
    };

    State(const std::string& name, StateMachine* machine, State* parent = nullptr);
    virtual ~State() = default;

    const std::string& getName() const { return name; }
    State* getParent() const { return parent; }
    StateMachine* getMachine() const { return machine; }
    bool isActive() const { return active; }
    HistoryType getHistoryType() const { return historyType; }

    void setEntryAction(std::function<void()> action) { entryAction = action; }
    void setExitAction(std::function<void()> action) { exitAction = action; }
    void setHistoryType(HistoryType type) { historyType = type; }

    void addChild(State* child);
    State* getChild(const std::string& name) const;
    const std::vector<State*>& getChildren() const { return children; }

    void addTransition(const std::string& event, State* target, std::function<bool()> guard = []() { return true; });
    State* getTransitionTarget(const std::string& event) const;
    bool isGuardSatisfied(const std::string& event) const;

    virtual void enter();
    virtual void exit();
    virtual void update() {};

    void activate();
    void deactivate();

    State* getLastActiveChild() const { return lastActiveChild; }
    void setLastActiveChild(State* child) { lastActiveChild = child; }

private:
    std::string name;
    StateMachine* machine;
    State* parent;
    bool active;
    HistoryType historyType;
    std::vector<State*> children;
    std::map<std::string, State*> transitions;
    std::map<std::string, std::function<bool()>> guards;
    std::function<void()> entryAction;
    std::function<void()> exitAction;
    State* lastActiveChild;
};

class StateMachine {
public:
    StateMachine();
    ~StateMachine();

    void loadFromJson(const std::string& jsonPath);
    void transition(const std::string& event);
    void update();
    void reset();

    State* getCurrentState() const { return currentState; }
    State* getState(const std::string& name) const;
    void addState(State* state);

    void setCurrentState(State* state);

    // 注册动作和守卫函数
    void registerAction(const std::string& name, std::function<void()> action);
    void registerGuard(const std::string& name, std::function<bool()> guard);

    std::function<void()> getAction(const std::string& name) const;
    std::function<bool()> getGuard(const std::string& name) const;

private:
    State* rootState;
    State* currentState;
    std::map<std::string, State*> states;
    std::map<std::string, std::function<void()>> actions;
    std::map<std::string, std::function<bool()>> guards;

    State* createStateFromJson(const JsonValue& json, State* parent = nullptr);
    void activateStateHierarchy(State* state);
    void deactivateStateHierarchy(State* state);
public:
    void restoreHistory(State* state);
private:
};

#endif // STATE_MACHINE_H
