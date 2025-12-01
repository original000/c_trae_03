#include <iostream>
#include <cstdlib>
#include <ctime>
#include "StateMachine.h"

using namespace std;

// 全局变量用于跟踪状态变化
int stateChangeCount = 0;
string lastState;

// 动作函数
void entryDoorLock() {
    cout << "Entering DoorLock state" << endl;
    stateChangeCount++;
    lastState = "DoorLock";
}

void exitDoorLock() {
    cout << "Exiting DoorLock state" << endl;
    stateChangeCount++;
}

void entryLocked() {
    cout << "Entering Locked state" << endl;
    stateChangeCount++;
    lastState = "Locked";
}

void exitLocked() {
    cout << "Exiting Locked state" << endl;
    stateChangeCount++;
}

void entryUnlocked() {
    cout << "Entering Unlocked state" << endl;
    stateChangeCount++;
    lastState = "Unlocked";
}

void exitUnlocked() {
    cout << "Exiting Unlocked state" << endl;
    stateChangeCount++;
}

void entryClosed() {
    cout << "Entering Closed state" << endl;
    stateChangeCount++;
    lastState = "Closed";
}

void exitClosed() {
    cout << "Exiting Closed state" << endl;
    stateChangeCount++;
}

void entryOpen() {
    cout << "Entering Open state" << endl;
    stateChangeCount++;
    lastState = "Open";
}

void exitOpen() {
    cout << "Exiting Open state" << endl;
    stateChangeCount++;
}

int main() {
    // 初始化随机数生成器
    srand(time(nullptr));
    
    // 创建状态机
    StateMachine machine;
    
    // 注册动作函数
    machine.registerAction("entryDoorLock", entryDoorLock);
    machine.registerAction("exitDoorLock", exitDoorLock);
    machine.registerAction("entryLocked", entryLocked);
    machine.registerAction("exitLocked", exitLocked);
    machine.registerAction("entryUnlocked", entryUnlocked);
    machine.registerAction("exitUnlocked", exitUnlocked);
    machine.registerAction("entryClosed", entryClosed);
    machine.registerAction("exitClosed", exitClosed);
    machine.registerAction("entryOpen", entryOpen);
    machine.registerAction("exitOpen", exitOpen);
    
    // 从JSON文件加载状态机
    try {
        machine.loadFromJson("door_lock.json");
        cout << "State machine loaded successfully" << endl;
    } catch (const exception& e) {
        cerr << "Error loading state machine: " << e.what() << endl;
        return 1;
    }
    
    // 定义可能的事件
    vector<string> events = {"unlock", "lock", "open", "close"};
    
    // 模拟1000次随机事件
    cout << "\nSimulating 1000 random events..." << endl;
    for (int i = 0; i < 1000; i++) {
        // 随机选择一个事件
        string event = events[rand() % events.size()];
        
        // 触发事件
        machine.transition(event);
        
        // 定期输出状态
        if ((i + 1) % 100 == 0) {
            cout << "After " << (i + 1) << " events, current state: " << machine.getCurrentState()->getName() << endl;
        }
    }
    
    // 输出最终结果
    cout << "\nSimulation completed!" << endl;
    cout << "Total state changes: " << stateChangeCount << endl;
    cout << "Final state: " << machine.getCurrentState()->getName() << endl;
    cout << "Last state: " << lastState << endl;
    
    // 验证最终状态是否合理
    string finalState = machine.getCurrentState()->getName();
    if (finalState == "Locked" || finalState == "Closed" || finalState == "Open") {
        cout << "\n✓ Final state is valid!" << endl;
        return 0;
    } else {
        cout << "\n✗ Final state is invalid!" << endl;
        return 1;
    }
}
