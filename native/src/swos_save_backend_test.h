#pragma once
#include <rex/system/xam/content_manager.h>
#include <rex/system/xam/user_profile.h>
#include <rex/filesystem/vfs.h>
#include <rex/filesystem/file.h>

// Runs only with an explicit development flag and a dedicated user-data root.
// This exercises real content mounting and virtual filesystem IO across two
// processes; it does not claim to serialize the game's competition structures.
void SwosTestSaveBackend(rex::Runtime& runtime){
  const auto phase=REXCVAR_GET(swos_save_backend_test);
  if(phase!="create"&&phase!="read")throw std::runtime_error("Invalid save-backend test phase");
  if(runtime.user_data_root().filename()!="save-backend-roundtrip")throw std::runtime_error("Save-backend test requires its dedicated user-data directory");
  auto* kernel=runtime.kernel_state();auto* manager=kernel->content_manager();auto* vfs=kernel->file_system();
  rex::system::xam::XCONTENT_AGGREGATE_DATA data{};
  data.device_id=1;data.content_type=rex::system::XContentType::kSavedGame;
  data.title_id=0x58410869;data.set_file_name("CODEX_SAVE_BACKEND_PROBE");data.set_display_name(u"Codex backend test - not a competition");
  const auto xuid=kernel->user_profile()->xuid();data.xuid=xuid;
  const auto require=[](uint32_t status,const char* operation){if(status!=0)throw std::runtime_error(fmt::format("Save-backend {} failed: {:08X}",operation,status));};
  constexpr char mount[]="SWOSTEST";
  if(phase=="create"){
    require(manager->CreateContent(mount,xuid,data),"CreateContent");
    require(manager->WriteContentHeaderFile(xuid,data),"WriteContentHeaderFile");
  }else{
    uint32_t license=0;require(manager->OpenContent(mount,xuid,data,license),"OpenContent after restart");
    const auto packages=manager->ListContent(1,xuid,rex::system::XContentType::kSavedGame,0x58410869);
    if(std::none_of(packages.begin(),packages.end(),[&](const auto& p){return p.file_name()==data.file_name();}))throw std::runtime_error("Saved package missing from content enumeration");
  }
  std::vector<uint8_t> expected(65537);for(size_t i=0;i<expected.size();i++)expected[i]=uint8_t((i*37+(i>>8)*11)^0xA5);
  rex::filesystem::File* file=nullptr;rex::filesystem::FileAction action;
  require(vfs->OpenFile(nullptr,"SWOSTEST:\\ROUNDTRIP.DAT",phase=="create"?rex::filesystem::FileDisposition::kCreate:rex::filesystem::FileDisposition::kOpen,
    phase=="create"?rex::filesystem::FileAccess::kGenericWrite:rex::filesystem::FileAccess::kGenericRead,false,true,&file,&action),"VFS OpenFile");
  std::vector<uint8_t> actual(expected.size());size_t offset=0;
  for(size_t chunk:{size_t(4093),size_t(32768),size_t(28676)}){
    size_t transferred=0;
    const auto status=phase=="create"?file->WriteSync(std::span<const uint8_t>(expected.data()+offset,chunk),offset,&transferred):file->ReadSync(std::span<uint8_t>(actual.data()+offset,chunk),offset,&transferred);
    if(status||transferred!=chunk){file->Destroy();require(status?status:1,"VFS transfer length");}
    offset+=chunk;
  }
  file->Destroy();
  if(phase=="read"&&actual!=expected)throw std::runtime_error("Save-backend readback differs after process restart");
  require(manager->CloseContent(mount),"CloseContent");
  if(vfs->ResolvePath("SWOSTEST:\\ROUNDTRIP.DAT"))throw std::runtime_error("Content mount remains after CloseContent");
  std::ofstream report(runtime.user_data_root()/(phase+".json"));
  report<<"{\"phase\":\""<<phase<<"\",\"bytes\":65537,\"contentAndVfsPassed\":true,\"competitionSerializerTested\":false}\n";report.close();
  REXLOG_INFO("SWOS save-backend {} passed: 65537 bytes, content mount and VFS IO; competition serializer not tested",phase);
  std::exit(0);
}
