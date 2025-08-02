/**
 * @file side.cpp
 * 
 * @brief 侧面控制类实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "control/side.h"
#include <iostream>
#include <cstring>

using namespace openexo;

Side::Side(SideType type) : _type(type)
{
    _initialized = false;
    _update_count = 0;
    
    // 初始化状态
    memset(&_state, 0, sizeof(_state));
    _state.side_id = (int)type;
    _state.is_enabled = false;
    
    // 创建关节对象
    _hip_joint = std::make_unique<Joint>(JointTypeEnum::HIP, _getMotorId(JointTypeEnum::HIP));
    _knee_joint = std::make_unique<Joint>(JointTypeEnum::KNEE, _getMotorId(JointTypeEnum::KNEE));
    _ankle_joint = std::make_unique<Joint>(JointTypeEnum::ANKLE, _getMotorId(JointTypeEnum::ANKLE));
}

Side::~Side()
{
    // 智能指针会自动清理
}

bool Side::init()
{
    const char* side_names[] = {"左侧", "右侧"};
    std::cout << "Side: 初始化" << side_names[static_cast<int>(_type)] << "外骨骼" << std::endl;
    
    // 初始化所有关节
    bool success = true;
    success &= _hip_joint->init();
    success &= _knee_joint->init();
    success &= _ankle_joint->init();
    
    if (success)
    {
        _initialized = true;
        _update_count = 0;
        _state.is_enabled = true;
        std::cout << "Side: " << side_names[static_cast<int>(_type)] << "外骨骼初始化成功" << std::endl;
    }
    else
    {
        std::cerr << "Side: " << side_names[static_cast<int>(_type)] << "外骨骼初始化失败" << std::endl;
    }
    
    return success;
}

void Side::update(const openexo::SideData& side_data)
{
    if (!_initialized)
    {
        std::cerr << "Side: 侧面未初始化 (类型: " << static_cast<int>(_type) << ")" << std::endl;
        return;
    }
    
    _update_count++;
    
    // 更新各关节
    _hip_joint->update(side_data.hip_data);
    _knee_joint->update(side_data.knee_data);
    _ankle_joint->update(side_data.ankle_data);
    
    // 更新侧面状态
    _state.hip_state = _hip_joint->getState();
    _state.knee_state = _knee_joint->getState();
    _state.ankle_state = _ankle_joint->getState();
    _state.timestamp = side_data.timestamp;
    
    // 每1000次更新输出一次状态
    if (_update_count % 1000 == 0)
    {
        const char* side_names[] = {"左侧", "右侧"};
        std::cout << "Side " << side_names[static_cast<int>(_type)] << ": 更新计数 " << _update_count << std::endl;
    }
}

void Side::setJointTorques(float hip_torque, float knee_torque, float ankle_torque)
{
    if (!_initialized)
    {
        std::cerr << "Side: 侧面未初始化，无法设置扭矩" << std::endl;
        return;
    }
    
    _hip_joint->setTargetTorque(hip_torque);
    _knee_joint->setTargetTorque(knee_torque);
    _ankle_joint->setTargetTorque(ankle_torque);
}

openexo::SideState Side::getState() const
{
    return _state;
}

Joint* Side::getJoint(JointType type)
{
    switch (type)
    {
        case JointTypeEnum::HIP:
            return _hip_joint.get();
        case JointTypeEnum::KNEE:
            return _knee_joint.get();
        case JointTypeEnum::ANKLE:
            return _ankle_joint.get();
        default:
            return nullptr;
    }
}

void Side::reset()
{
    const char* side_names[] = {"左侧", "右侧"};
    std::cout << "Side: 重置" << side_names[static_cast<int>(_type)] << "外骨骼" << std::endl;
    
    _update_count = 0;
    
    // 重置所有关节
    _hip_joint->reset();
    _knee_joint->reset();
    _ankle_joint->reset();
    
    // 重置状态
    _state.is_enabled = true;
    memset(&_state.hip_state, 0, sizeof(_state.hip_state));
    memset(&_state.knee_state, 0, sizeof(_state.knee_state));
    memset(&_state.ankle_state, 0, sizeof(_state.ankle_state));
}

int Side::_getMotorId(JointType joint_type)
{
    // 电机ID分配规则：
    // 左侧：髋关节=1, 膝关节=2, 踝关节=3
    // 右侧：髋关节=4, 膝关节=5, 踝关节=6
    
    int base_id = (_type == SideEnum::LEFT) ? 1 : 4;
    
    switch (joint_type)
    {
        case JointTypeEnum::HIP:
            return base_id;
        case JointTypeEnum::KNEE:
            return base_id + 1;
        case JointTypeEnum::ANKLE:
            return base_id + 2;
        default:
            return 0;
    }
}
