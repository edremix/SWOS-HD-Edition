#pragma once
#include <rex/input/input_driver.h>
#include <array>
using rex::X_STATUS;
using rex::X_RESULT;
class SwosTestPads final : public rex::input::InputDriver {
 public:
  SwosTestPads():InputDriver(nullptr,0){}
  std::array<bool,3> connected{true,true,true};
  X_STATUS Setup() override{return X_STATUS_SUCCESS;}
  void EnumerateDevices(std::vector<rex::input::DeviceInfo>& out) override{for(unsigned i=0;i<3;i++)if(connected[i]){rex::input::DeviceInfo d{};d.id=static_cast<rex::input::DeviceId>(100+i);d.name="SWOS isolated test pad";out.push_back(d);}}
  X_RESULT GetDeviceState(rex::input::DeviceId id,rex::input::X_INPUT_STATE* out) override{unsigned i=unsigned(id)-100;if(i>=3||!connected[i])return X_ERROR_DEVICE_NOT_CONNECTED;*out={};out->gamepad.buttons=uint16_t(0x1000u<<i);return X_ERROR_SUCCESS;}
  X_RESULT GetDeviceCapabilities(rex::input::DeviceId,uint32_t,rex::input::X_INPUT_CAPABILITIES* out) override{*out={};out->gamepad.thumb_lx=32767;out->gamepad.thumb_ly=32767;return X_ERROR_SUCCESS;}
  X_RESULT SetDeviceVibration(rex::input::DeviceId,rex::input::X_INPUT_VIBRATION*) override{return X_ERROR_SUCCESS;}
  X_RESULT GetDeviceKeystroke(rex::input::DeviceId,uint32_t,rex::input::X_INPUT_KEYSTROKE*) override{return X_ERROR_EMPTY;}
};
inline void SwosTestControllerRouting(rex::Runtime& runtime){
 if(runtime.user_data_root().filename()!="controller-engine-test")throw std::runtime_error("Controller test requires isolated data root");
 unsigned passed=0;auto check=[&](bool ok){if(!ok)throw std::runtime_error("Controller routing regression");passed++;};
 rex::input::InputSystem input(nullptr);auto driver=std::make_unique<SwosTestPads>();auto* pads=driver.get();input.AddDriver(std::move(driver));input.SetDeviceAssignment(std::make_unique<rex::input::SharedAssignment>());
 rex::input::X_INPUT_STATE state{};check(input.GetStateForUI(0,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x7000);check(input.GetStateForUI(1,&state)==X_ERROR_DEVICE_NOT_CONNECTED);
 pads->connected[0]=false;check(input.GetStateForUI(0,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x6000);
 pads->connected[0]=true;check(input.GetStateForUI(0,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x7000);
 input.SetDeviceAssignment(std::make_unique<rex::input::SlotAssignment>());check(input.GetStateForUI(0,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x1000);check(input.GetStateForUI(1,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x2000);check(input.GetStateForUI(2,&state)==X_ERROR_SUCCESS&&uint16_t(state.gamepad.buttons)==0x4000);
 auto* live=static_cast<rex::input::InputSystem*>(runtime.input_system());std::array<bool,4> users{};for(unsigned i=0;i<4;i++)users[i]=live->GetStateForUI(i,&state)==X_ERROR_SUCCESS;
 std::filesystem::create_directories(runtime.user_data_root());std::ofstream report(runtime.user_data_root()/"controller-routing.json");report<<"{\"passed\":"<<passed<<",\"shared\":"<<(REXCVAR_GET(swos_shared_controller)?"true":"false")<<",\"liveConnectedUsers\":[";for(unsigned i=0;i<4;i++){if(i)report<<',';report<<(users[i]?"true":"false");}report<<"],\"physicalButtonPlaytest\":false}\n";report.close();std::exit(0);
}
