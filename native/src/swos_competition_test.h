#pragma once
#include <set>
extern void sub_821DEE30(PPCContext&,uint8_t*);
extern void sub_821D8D98(PPCContext&,uint8_t*);
extern void sub_82180878(PPCContext&,uint8_t*);
extern void sub_821DF300(PPCContext&,uint8_t*);
extern void sub_821E2CE0(PPCContext&,uint8_t*);
extern void sub_82187370(PPCContext&,uint8_t*);
extern void sub_82189038(PPCContext&,uint8_t*);
extern void sub_82188A30(PPCContext&,uint8_t*);
extern void sub_821DE638(PPCContext&,uint8_t*);

// Execute the actual recompiled qualification and standings-sort routines.
// The game is never started; restore the mapped data section after each fixture.
void SwosTestCompetitionEngine(rex::Runtime& runtime){
  if(runtime.user_data_root().filename()!="competition-engine-test")throw std::runtime_error("Competition test requires its isolated data root");
  auto* memory=swos_guest_memory;auto* base=memory->TranslateVirtual<uint8_t*>(0);
  constexpr uint32_t dataAddress=0x82490000,dataSize=0x254B4C,table=0x82538778;
  const std::vector<uint8_t> saved(base+dataAddress,base+dataAddress+dataSize);
  const auto put16=[&](uint32_t at,uint16_t value){base[at]=value>>8;base[at+1]=value;};
  const auto put32=[&](uint32_t at,uint32_t value){for(unsigned b=0;b<4;b++)base[at+b]=uint8_t(value>>(24-8*b));};
  const auto state=memory->SystemHeapAlloc(0x6000),stack=memory->SystemHeapAlloc(0x10000);
  if(!state||!stack)throw std::runtime_error("Competition test allocation failed");
  struct Fixture {const char* name;unsigned id,groups,perGroup;};
  const Fixture fixtures[]={{"UEFA36-id0",0,6,6},{"UEFA36-id1",1,6,6},{"UEFA36-id2",2,6,6},{"World32-id3",3,8,4},{"World32-id4",4,8,4},{"Euro24-id21",21,6,4},{"Euro24-id22",22,6,4}};
  std::filesystem::create_directories(runtime.user_data_root());
  std::ofstream report(runtime.user_data_root()/"qualification.json");if(!report)throw std::runtime_error("Cannot create competition test report");report<<"{\"guestRoutine\":\"821DEE30\",\"fullTournamentPlayed\":false,\"fixtures\":[";
  std::ofstream progression(runtime.user_data_root()/"progression.json");
  if(!progression)throw std::runtime_error("Cannot create progression report");
  progression<<"{\"fullTournamentPlayed\":false,\"roundInitializationDrivenByHarness\":true,\"fixtures\":[";
  unsigned progressionIndex=0,progressionFailed=0;
  std::array<std::vector<uint8_t>,23> qualifiedSeeds;
  unsigned failed=0,index=0;
  for(const auto& f:fixtures)for(unsigned scenario=0;scenario<4;scenario++){
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+state,0,0x6000);std::memset(base+table,0,0x1000);
    const unsigned count=f.groups*f.perGroup;const uint32_t stage=state+0x2000;
    base[state+46]=uint8_t(f.id);put16(stage+356,16);put16(stage+362,f.groups);put16(stage+364,f.perGroup);
    put16(table+50,count);put16(table+80,f.groups);put16(table+82,f.perGroup);
    std::set<unsigned> expected;
    std::vector<unsigned> thirdGroups;for(unsigned g=0;g<f.groups;g++)thirdGroups.push_back(g);
    std::sort(thirdGroups.begin(),thirdGroups.end(),[&](unsigned a,unsigned b){
      if(scenario==1&&a%3!=b%3)return a%3>b%3;
      if(scenario==2)return a<b; // Equal record: alphabetical test names.
      return a>b; // Goal difference, or goals scored with equal difference.
    });
    for(unsigned g=0;g<f.groups;g++)for(unsigned rank=0;rank<f.perGroup;rank++){
      const unsigned row=g*f.perGroup+rank,at=table+692+row*18;
      put16(table+110+row*2,row*18);base[state+282+row]=uint8_t(g);
      // Standings rows store offsets into the shared team-data bank, not addresses.
      const auto name=state+0x4000+row*64;std::snprintf(reinterpret_cast<char*>(base+name+5),24,"TEST%02u",row);put32(at,row*64);
      put16(at+4,f.perGroup-1);put16(at+6,f.perGroup-1-rank);put16(at+10,rank);
      unsigned goalsFor=100+g,goalsAgainst=rank,points=3*(f.perGroup-1-rank);
      if(rank==2){if(scenario==1)points+=g%3;if(scenario==2)goalsFor=100;if(scenario==3)goalsAgainst=50+g;}
      put16(at+12,goalsFor);put16(at+14,goalsAgainst);put16(at+16,points);
      if(rank<2||(rank==2&&f.groups==6&&std::find(thirdGroups.begin(),thirdGroups.begin()+4,g)!=thirdGroups.begin()+4))expected.insert(row);
    }
    put32(0x824AF270,state+0x4000);
    put32(0x824F298C,state);put32(0x824F2990,stage);put32(0x824F2994,table);put32(0x824F2998,table);
    PPCContext context{};context.r1.u64=stack+0xFF00;
    const auto guard=table+692+count*18;std::memset(base+guard,0xA7,64);
    REXLOG_INFO("SWOS qualification fixture begin: {} scenario={}",f.name,scenario);
    sub_821DEE30(context,base);
    std::set<unsigned> actual;bool valid=true;
    for(unsigned i=0;i<16;i++){const unsigned row=base[state+90+i];if(row>=count||!actual.insert(row).second)valid=false;}
    const bool guardIntact=std::all_of(base+guard,base+guard+64,[](uint8_t byte){return byte==0xA7;});
    const bool passed=valid&&actual==expected&&guardIntact;if(!passed)++failed;
    if(!scenario)qualifiedSeeds[f.id].assign(base+state+90,base+state+90+count);
    if(index++)report<<',';
    report<<"{\"name\":\""<<f.name<<"\",\"scenario\":"<<scenario<<",\"teams\":"<<count<<",\"guardIntact\":"<<(guardIntact?"true":"false")<<",\"passed\":"<<(passed?"true":"false")<<",\"selected\":[";
    for(unsigned i=0;i<16;i++){if(i)report<<',';report<<unsigned(base[state+90+i]);}report<<"]}";report.flush();
    REXLOG_INFO("SWOS qualification fixture {}: passed={} selected={} expected={}",f.name,passed,actual.size(),expected.size());
    std::vector<uint8_t> entrants(base+state+90,base+state+106);
    bool chainPassed=passed;
    for(unsigned round=0;round<4;round++){
      const unsigned matches=unsigned(entrants.size()/2);
      put16(state+84,round+1);put16(state+88,0);
      put16(stage+348,0);put16(stage+356,matches);put16(stage+466,0);
      put16(table+50,matches);put16(table+80,matches);
      std::vector<uint8_t> winners;
      for(unsigned match=0;match<matches;match++){
        const unsigned flip=(scenario+round+match)%2;
        base[table+138+match]=uint8_t(flip);
        base[table+718+match*2]=entrants[match*2];base[table+719+match*2]=entrants[match*2+1];
        winners.push_back(entrants[match*2+flip]);
      }
      put32(0x824F298C,state);put32(0x824F2990,stage);put32(0x824F2994,table);put32(0x824F2998,table);
      PPCContext next{};next.r1.u64=stack+0xFF00;sub_821DF300(next,base);
      if(!std::equal(winners.begin(),winners.end(),base+state+90))chainPassed=false;
      entrants.assign(base+state+90,base+state+90+matches);
    }
    // Exercise the actual terminal branch twice: completion must be idempotent.
    constexpr uint32_t tournament=0x82538358;
    std::memset(base+tournament,0,0x400);put16(tournament+82,5);put16(tournament+84,4);
    base[tournament+90]=entrants.front();
    for(unsigned repeat=0;repeat<2;repeat++){
      PPCContext finish{};finish.r1.u64=stack+0xFF00;sub_821E2CE0(finish,base);
      if(base[tournament+3]!=2||base[tournament+89]!=1||base[tournament+85]!=4||base[tournament+90]!=entrants.front())chainPassed=false;
    }
    if(!chainPassed){++progressionFailed;++failed;}
    if(progressionIndex++)progression<<',';
    progression<<"{\"name\":\""<<f.name<<"\",\"scenario\":"<<scenario<<",\"rounds\":4,\"champion\":"<<unsigned(entrants.front())<<",\"passed\":"<<(chainPassed?"true":"false")<<"}";progression.flush();
  }
  progression<<"],\"failed\":"<<progressionFailed<<"}\n";progression.close();
  std::memcpy(base+dataAddress,saved.data(),saved.size());report<<"],\"failed\":"<<failed<<"}\n";report.close();
  std::ofstream schedule(runtime.user_data_root()/"schedule.json");
  if(!schedule)throw std::runtime_error("Cannot create schedule test report");
  schedule<<"{\"guestRoutine\":\"821D8D98\",\"fullTournamentPlayed\":false,\"fixtures\":[";
  unsigned scheduleIndex=0,scheduleFailed=0;
  std::vector<std::pair<unsigned,unsigned>> firstLeg;
  const auto get32=[&](uint32_t at){return uint32_t(base[at])<<24|uint32_t(base[at+1])<<16|uint32_t(base[at+2])<<8|base[at+3];};
  for(const auto& f:fixtures)for(unsigned leg=0;leg<2;leg++){
    if(!leg)firstLeg.clear();
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+table,0,0x1000);
    base[table+46]=uint8_t(f.id);put16(table+82,f.perGroup);put16(table+96,leg);
    for(unsigned row=0;row<f.groups*f.perGroup;row++)base[table+238+row]=uint8_t(row);
    bool passed=true;unsigned matches=0;
    for(unsigned group=0;group<f.groups;group++){
      std::set<std::pair<unsigned,unsigned>> pairs;
      std::set<unsigned> roundTeams;
      put16(table+92,group);
      for(unsigned match=0;match<f.perGroup*(f.perGroup-1)/2;match++){
        if(match%(f.perGroup/2)==0)roundTeams.clear();
        put16(table+460,match);PPCContext context{};context.r1.u64=stack+0xFF00;
        sub_821D8D98(context,base);
        const auto a=get32(0x824F2988),b=get32(0x824F298C);
        const auto lo=table+group*f.perGroup*18,hi=lo+f.perGroup*18;
        if(a<lo||a>=hi||b<lo||b>=hi||(a-table)%18||(b-table)%18||a==b){passed=false;continue;}
        const unsigned home=(a-table)/18,away=(b-table)/18;
        if(!roundTeams.insert(home).second||!roundTeams.insert(away).second)passed=false;
        if(!leg)firstLeg.emplace_back(home,away);
        else {const auto position=group*f.perGroup*(f.perGroup-1)/2+match;
          if(position>=firstLeg.size()||firstLeg[position]!=std::make_pair(away,home))passed=false;}
        if(!pairs.insert(std::minmax(home,away)).second)passed=false;
        ++matches;
      }
      if(pairs.size()!=f.perGroup*(f.perGroup-1)/2)passed=false;
    }
    if(!passed){++scheduleFailed;++failed;}
    if(scheduleIndex++)schedule<<',';
    schedule<<"{\"name\":\""<<f.name<<"\",\"leg\":"<<leg<<",\"matches\":"<<matches<<",\"passed\":"<<(passed?"true":"false")<<"}";
  }
  schedule<<"],\"failed\":"<<scheduleFailed<<"}\n";schedule.close();
  std::ofstream knockout(runtime.user_data_root()/"knockout.json");
  if(!knockout)throw std::runtime_error("Cannot create knockout test report");
  unsigned knockoutTests=0,knockoutFailed=0;
  for(unsigned matches:{8u,4u,2u,1u})for(unsigned mask=0;mask<(1u<<matches);mask++){
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+table,0,0x1000);
    put16(table+80,matches);
    std::vector<uint8_t> expected(matches*2);
    for(unsigned match=0;match<matches;match++){
      const auto flip=(mask>>match)&1;
      base[table+138+match]=uint8_t(flip);
      base[table+718+match*2]=uint8_t(match*2);
      base[table+719+match*2]=uint8_t(match*2+1);
      expected[match]=uint8_t(match*2+flip);
      expected[matches+match]=uint8_t(match*2+1-flip);
    }
    const auto guard=table+718+matches*2;std::memset(base+guard,0xA7,32);
    PPCContext context{};context.r1.u64=stack+0xFF00;sub_82180878(context,base);
    const bool passed=std::equal(expected.begin(),expected.end(),base+table+718)&&
      std::all_of(base+guard,base+guard+32,[](uint8_t b){return b==0xA7;});
    ++knockoutTests;if(!passed){++knockoutFailed;++failed;}
  }
  knockout<<"{\"guestRoutine\":\"82180878\",\"fullTournamentPlayed\":false,\"tests\":"<<knockoutTests
    <<",\"failed\":"<<knockoutFailed<<",\"roundMatchCounts\":[8,4,2,1],\"allWinnerCombinations\":true}\n";
  knockout.close();
  std::ofstream automatic(runtime.user_data_root()/"automatic-rounds.json");
  if(!automatic)throw std::runtime_error("Cannot create automatic round report");
  automatic<<"{\"fullTournamentPlayed\":false,\"winnerFlagsProvidedByHarness\":false,\"scoreInputsProvidedByHarness\":true,\"fixtures\":[";
  unsigned automaticIndex=0,automaticFailed=0,automaticScored=0;
  const auto teamBank=memory->SystemHeapAlloc(0x10000);
  if(!teamBank)throw std::runtime_error("Cannot allocate diagnostic team bank");
  constexpr uint32_t tournament=0x82538358;
  for(const auto& f:fixtures)for(unsigned pattern=0;pattern<3;pattern++){
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+tournament,0,0x1000);
    // Headless startup has no frontend localization manager. Supply an empty
    // language bank so the original resolver takes its source-text fallback.
    // No qualification, pairing or round routine is replaced.
    std::memset(base+state+0x5000,0,0x100);
    put32(0x824E30C8,state+0x5000);
    std::memset(base+0x824F07E8,0,16);
    std::memset(base+0x824E5550,0,8);
    // Cup initialization resolves numeric team IDs through the loaded team bank.
    // Provide complete records, rather than the short names used by sort tests.
    std::memset(base+teamBank,0,0x10000);
    const unsigned teamCount=f.groups*f.perGroup;
    for(unsigned i=0;i<teamCount;i++){
      put16(teamBank+i*684,i);
      std::snprintf(reinterpret_cast<char*>(base+teamBank+i*684+5),24,"TEST%02u",i);
    }
    put32(0x824AF270,teamBank);put16(0x82509E4C,teamCount);
    put16(0x82502070,0xFFFF);put16(0x82500178,0xFFFF);put16(0x82500618,0xFFFF);
    base[tournament+46]=uint8_t(f.id);put16(tournament+50,f.groups*f.perGroup);
    put16(tournament+82,5);put16(tournament+84,1);
    put16(tournament+60,1);put16(tournament+62,3);put16(tournament+64,2);put16(tournament+66,8);
    for(unsigned i=0;i<f.groups*f.perGroup;i++){put16(tournament+154+i*2,i);base[tournament+90+i]=uint8_t(i);}
    std::copy(qualifiedSeeds[f.id].begin(),qualifiedSeeds[f.id].end(),base+tournament+90);
    for(unsigned i=0;i<teamCount;i++)base[tournament+282+i]=uint8_t(i/f.perGroup);
    for(unsigned round=1;round<=4;round++){
      const auto stageAt=tournament+round*118;
      put16(stageAt+354,32u>>round);put16(stageAt+356,16u>>round);
      put16(stageAt+366,1);put16(stageAt+368,1);put16(stageAt+370,1);
      put16(stageAt+372,1);base[stageAt+374]=1;
    }
    // Avoid the career/season UI branch following initialization.
    put16(0x82509520,0); // g_gameType: standalone diagnostic, not career/season.
    PPCContext init{};init.r1.u64=stack+0xFF00;sub_82187370(init,base);
    std::set<unsigned> expectedTeams(qualifiedSeeds[f.id].begin(),qualifiedSeeds[f.id].begin()+16);
    bool passed=true;unsigned rounds=0;
    for(unsigned round=1;round<=4;round++){
      const unsigned count=32u>>round,matches=count/2;
      const unsigned actualCount=(unsigned(base[table+50])<<8)|base[table+51];
      std::set<unsigned> actualTeams;for(unsigned i=0;i<count;i++)actualTeams.insert(base[table+718+i]);
      if(actualCount!=count||actualTeams!=expectedTeams||base[tournament+46]!=f.id){passed=false;break;}
      std::set<unsigned> winners;
      for(unsigned match=0;match<matches;match++){
        const unsigned flip=pattern==0?0:pattern==1?1:((round+match)&1);
        const auto homeId=base[table+718+match*2],awayId=base[table+719+match*2];
        put32(0x824F2988,teamBank+homeId*684);put32(0x824F298C,teamBank+awayId*684);
        put16(0x824A7C90,flip?1:2);put16(0x8253B4C8,flip?2:1);
        PPCContext result{};result.r1.u64=stack+0xFF00;sub_82189038(result,base);
        const auto flags=base[0x824F2983];
        if((flags&3)!=(2|flip))passed=false;
        base[table+138+match]=flags;winners.insert(base[table+718+match*2+flip]);++automaticScored;
      }
      REXLOG_INFO("SWOS automatic round begin: {} pattern={} round={}",f.name,pattern,round);
      PPCContext advance{};advance.r1.u64=stack+0xFF00;sub_821E2CE0(advance,base);
      ++rounds;
      if(round<4){
        if(base[tournament+85]!=round+1||base[tournament+89]!=0){passed=false;break;}
        expectedTeams=std::move(winners);
      }else if(base[tournament+3]!=2||base[tournament+89]!=1)passed=false;
    }
    if(!passed){++automaticFailed;++failed;}
    if(automaticIndex++)automatic<<',';
    automatic<<"{\"name\":\""<<f.name<<"\",\"pattern\":"<<pattern<<",\"rounds\":"<<rounds<<",\"passed\":"<<(passed?"true":"false")<<"}";automatic.flush();
  }
  automatic<<"],\"matchesScored\":"<<automaticScored<<",\"failed\":"<<automaticFailed<<"}\n";automatic.close();
  std::ofstream scoring(runtime.user_data_root()/"scoring.json");
  if(!scoring)throw std::runtime_error("Cannot create scoring report");
  scoring<<"{\"guestRoutine\":\"82189038\",\"winnerFlagsProvidedByHarness\":false,\"fixtures\":[";
  unsigned scoringIndex=0,scoringFailed=0;
  struct ScoreCase {unsigned home,away,extraHome,extraAway,penHome,penAway,mode;unsigned priorHome=0,priorAway=0,awayRule=0;};
  std::vector<ScoreCase> scores;
  for(unsigned home=0;home<=8;home++)for(unsigned away=0;away<=8;away++)scores.push_back({home,away,0,0,0,0,0});
  scores.push_back({1,1,1,0,0,0,1});scores.push_back({1,1,0,1,0,0,1});
  scores.push_back({2,2,0,0,5,4,2});scores.push_back({2,2,0,0,4,5,2});
  scores.push_back({2,0,0,0,0,0,3,0,3,0});scores.push_back({0,2,0,0,0,0,3,3,0,0});
  scores.push_back({1,0,0,0,0,0,3,0,1,0});
  scores.push_back({2,1,0,0,0,0,3,0,1,1});scores.push_back({0,1,0,0,0,0,3,2,1,1});
  for(const auto& score:scores){
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+table,0,0x1000);
    std::memset(base+state,0,0x6000);
    put16(table+44,1);put16(table+114,score.mode==1||score.mode==2?1:0);put16(table+126,score.mode==2?1:0);
    if(score.mode==3){put16(table+332,2);put16(table+330,1);put16(table+94,score.awayRule);}
    put32(0x824F2988,state+0x4000);put32(0x824F298C,state+0x4400);
    put16(0x824A7C90,score.home);put16(0x8253B4C8,score.away);
    put16(0x824A7C94,score.extraHome);put16(0x8253B4CC,score.extraAway);
    put16(0x824A7C98,score.penHome);put16(0x8253B4D0,score.penAway);
    put16(0x824F297A,score.priorHome);put16(0x824F297E,score.priorAway);
    PPCContext context{};context.r1.u64=stack+0xFF00;sub_82189038(context,base);
    const unsigned home=score.home+score.extraHome,away=score.away+score.extraAway;
    const unsigned aggregateHome=home+score.priorHome,aggregateAway=away+score.priorAway;
    const bool awayGoalDecision=score.awayRule&&aggregateHome==aggregateAway&&score.priorHome!=away;
    const bool decided=aggregateHome!=aggregateAway||score.mode==2||awayGoalDecision;
    const bool awayWins=aggregateHome==aggregateAway?(awayGoalDecision?away>score.priorHome:score.penAway>score.penHome):aggregateAway>aggregateHome;
    const unsigned expectedFlags=128+(decided?2:0)+(awayWins?1:0)+((score.mode==1||score.mode==2)?4:0)+(score.mode==2?8:0)+(score.mode==3?32:0)+(awayGoalDecision?16:0);
    const unsigned flags=base[0x824F2983],packed=(unsigned(base[0x824F2976])<<8)|base[0x824F2977];
    const bool passed=flags==expectedFlags&&packed==((home<<8)|away);
    if(!passed){++scoringFailed;++failed;}
    if(scoringIndex++)scoring<<',';
    scoring<<"{\"home\":"<<score.home<<",\"away\":"<<score.away<<",\"mode\":"<<score.mode<<",\"priorHome\":"<<score.priorHome<<",\"priorAway\":"<<score.priorAway<<",\"awayRule\":"<<score.awayRule<<",\"flags\":"<<flags<<",\"expectedFlags\":"<<expectedFlags<<",\"packedScore\":"<<packed<<",\"passed\":"<<(passed?"true":"false")<<"}";scoring.flush();
  }
  scoring<<"],\"failed\":"<<scoringFailed<<"}\n";scoring.close();
  std::ofstream profiles(runtime.user_data_root()/"profile-loading.json");
  if(!profiles)throw std::runtime_error("Cannot create profile loading report");
  profiles<<"{\"guestRoutine\":\"82188A30\",\"realProfileRecords\":true,\"fullTournamentPlayed\":false,\"fixtures\":[";
  const uint32_t descriptors[]={0x824A4E30,0x824A4E80,0x824A4EE8,0x824A4F50,0x824A4FC0,0x824A5020,0x824A5070};
  unsigned profileIndex=0,profileFailed=0;
  std::ofstream fullFlow(runtime.user_data_root()/"profile-flow.json");
  if(!fullFlow)throw std::runtime_error("Cannot create profile flow report");
  fullFlow<<"{\"fullTournamentPlayed\":false,\"uiAndCelebrationVerified\":false,\"scoreInputsProvidedByHarness\":true,\"groupMatchRoutine\":\"821DE638\",\"fixtures\":[";
  unsigned flowIndex=0,flowFailed=0;
  const auto get16=[&](uint32_t at){return unsigned(base[at])<<8|base[at+1];};
  for(const auto& f:fixtures){
    std::memcpy(base+dataAddress,saved.data(),saved.size());std::memset(base+tournament,0,0x1000);
    std::memset(base+state+0x5000,0,0x100);put32(0x824E30C8,state+0x5000);
    std::memset(base+0x824F07E8,0,16);std::memset(base+0x824E5550,0,8);
    const auto descriptor=swos_relocated_addresses.at(descriptors[profileIndex]);
    const unsigned count=f.groups*f.perGroup;
    const auto participants=descriptor+7+base[descriptor+7];
    std::set<unsigned> identities;
    for(unsigned i=0;i<count;i++){
      const unsigned country=base[participants+i*2],ordinal=base[participants+i*2+1];
      const auto file=rex::filesystem::GetExecutableFolder().parent_path()/"mods/2026-27-menu/game/data/box/data"/fmt::format("TEAM.{:03}",country);
      std::ifstream input(file,std::ios::binary);input.seekg(2+ordinal*684);
      input.read(reinterpret_cast<char*>(base+teamBank+i*684),684);
      if(!input||base[teamBank+i*684]!=country||base[teamBank+i*684+1]!=ordinal)throw std::runtime_error("Invalid profile participant record");
      const unsigned identity=country*256+ordinal;
      if(!identities.insert(identity).second)throw std::runtime_error("Duplicate profile participant");
      base[teamBank+i*684+4]=0; // No human/career ownership in isolated runtime.
      put16(tournament+154+i*2,identity);
    }
    put32(0x824AF270,teamBank);put16(0x82509E4C,count);
    put16(0x82502070,0xFFFF);put16(0x82500178,0xFFFF);put16(0x82500618,0xFFFF);
    put16(0x82509520,0);put32(0x824F2984,descriptor);
    REXLOG_INFO("SWOS real profile loading begin: {}",f.name);
    PPCContext context{};context.r1.u64=stack+0xFF00;sub_82188A30(context,base);
    bool passed=base[tournament+46]==f.id&&get16(tournament+50)==count&&get16(tournament+82)==5&&get16(tournament+354)==count&&
      get16(tournament+350)!=0&&get16(tournament+362)==f.groups&&get16(tournament+364)==f.perGroup&&get16(table+50)==count;
    for(unsigned round=1;round<=4;round++){
      const auto stageAt=tournament+round*118;
      passed=passed&&get16(stageAt+354)==(32u>>round)&&get16(stageAt+350)==0&&get16(stageAt+348)==0&&
        get16(stageAt+366)==0&&get16(stageAt+368)==1&&get16(stageAt+370)==1;
    }
    std::set<unsigned> loadedIdentities;
    for(unsigned i=0;i<count;i++){
      const auto offset=get32(table+692+i*18);
      if(offset>=count*684||offset%684){passed=false;continue;}
      loadedIdentities.insert(get16(teamBank+offset));
      if(!base[teamBank+offset+5])passed=false;
    }
    passed=passed&&loadedIdentities==identities;
    if(!passed){++profileFailed;++failed;}
    if(profileIndex++)profiles<<',';
    profiles<<"{\"name\":\""<<f.name<<"\",\"teams\":"<<get16(tournament+50)<<",\"stages\":"<<get16(tournament+82)<<",\"groups\":"<<get16(tournament+362)<<",\"perGroup\":"<<get16(tournament+364)<<",\"loadedIdentities\":"<<loadedIdentities.size()<<",\"firstOffset\":"<<get32(table+692)<<",\"rules\":[";
    for(unsigned round=1;round<=4;round++){if(round>1)profiles<<',';const auto st=tournament+round*118;
      profiles<<'['<<get16(st+348)<<','<<get16(st+366)<<','<<get16(st+368)<<','<<get16(st+370)<<']';}
    profiles<<"],\"passed\":"<<(passed?"true":"false")<<"}";profiles.flush();
    struct Standing {unsigned played=0,wins=0,draws=0,losses=0,gf=0,ga=0,points=0;};
    std::vector<Standing> oracle(count);
    std::vector<unsigned> membership(count);
    for(unsigned i=0;i<count;i++)membership[i]=base[tournament+282+i];
    bool flowPassed=passed;unsigned groupMatches=0,knockoutMatches=0,champion=0;
    const unsigned scheduled=f.groups*f.perGroup*(f.perGroup-1)/2;
    for(unsigned match=0;flowPassed&&match<scheduled;match++){
      PPCContext pairing{};pairing.r1.u64=stack+0xFF00;sub_821D8D98(pairing,base);
      const auto a=get32(0x824F2988),b=get32(0x824F298C);
      if(a<table||b<table||(a-table)%18||(b-table)%18||(a-table)/18>=count||(b-table)/18>=count){flowPassed=false;break;}
      const unsigned home=(a-table)/18,away=(b-table)/18;
      if(home==away||membership[home]!=membership[away]){flowPassed=false;break;}
      const bool draw=match%7==0;
      const unsigned hg=draw?1:home<away?2:1,ag=draw?1:home<away?1:2;
      put16(0x824A7C90,hg);put16(0x8253B4C8,ag);put16(0x824F2982,0);
      PPCContext game{};game.r1.u64=stack+0xFF00;sub_821DE638(game,base);++groupMatches;
      auto& h=oracle[home];auto& v=oracle[away];++h.played;++v.played;
      h.gf+=hg;h.ga+=ag;v.gf+=ag;v.ga+=hg;
      if(draw){++h.draws;++v.draws;++h.points;++v.points;}
      else if(hg>ag){++h.wins;++v.losses;h.points+=get16(table+98);}
      else{++v.wins;++h.losses;v.points+=get16(table+98);}
    }
    unsigned firstStatMismatch=999;
    for(unsigned i=0;i<count;i++){
      const auto row=table+692+i*18;const auto& o=oracle[i];
      const bool statsMatch=o.played==f.perGroup-1&&get16(row+4)==o.played&&get16(row+6)==o.wins&&get16(row+8)==o.draws&&
        get16(row+10)==o.losses&&get16(row+12)==o.gf&&get16(row+14)==o.ga&&get16(row+16)==o.points;
      if(!statsMatch&&firstStatMismatch==999){firstStatMismatch=i;REXLOG_INFO("SWOS group stats mismatch {} row={} expected={},{},{},{},{},{},{} actual={},{},{},{},{},{},{}",f.name,i,o.played,o.wins,o.draws,o.losses,o.gf,o.ga,o.points,get16(row+4),get16(row+6),get16(row+8),get16(row+10),get16(row+12),get16(row+14),get16(row+16));}
      flowPassed=flowPassed&&statsMatch;
    }
    const auto better=[&](unsigned a,unsigned b){
      const auto& x=oracle[a];const auto& y=oracle[b];
      if(x.points!=y.points)return x.points>y.points;
      const int xd=int(x.gf)-int(x.ga),yd=int(y.gf)-int(y.ga);
      if(xd!=yd)return xd>yd;if(x.gf!=y.gf)return x.gf>y.gf;
      return std::strcmp(reinterpret_cast<const char*>(base+teamBank+get32(table+692+a*18)+5),reinterpret_cast<const char*>(base+teamBank+get32(table+692+b*18)+5))<0;
    };
    std::set<unsigned> expectedQualifiers;std::vector<unsigned> thirds;
    // The initialized competition stores zero-based group IDs.
    for(unsigned group=0;group<f.groups;group++){
      std::vector<unsigned> members;for(unsigned i=0;i<count;i++)if(membership[i]==group)members.push_back(i);
      if(members.size()!=f.perGroup){flowPassed=false;continue;}
      std::sort(members.begin(),members.end(),better);expectedQualifiers.insert(members[0]);expectedQualifiers.insert(members[1]);thirds.push_back(members[2]);
    }
    if(f.groups==6){std::sort(thirds.begin(),thirds.end(),better);for(unsigned i=0;i<std::min<size_t>(4,thirds.size());i++)expectedQualifiers.insert(thirds[i]);}
    if(flowPassed){
      PPCContext advance{};advance.r1.u64=stack+0xFF00;sub_821E2CE0(advance,base);
      std::set<unsigned> actualQualifiers;for(unsigned i=0;i<16;i++)actualQualifiers.insert(base[table+718+i]);
      flowPassed=get16(tournament+84)==1&&actualQualifiers==expectedQualifiers;
    }
    for(unsigned round=1;flowPassed&&round<=4;round++){
      const unsigned teams=32u>>round;
      if(get16(table+50)!=teams){flowPassed=false;break;}
      std::set<unsigned> expectedWinners;
      for(unsigned match=0;match<teams/2;match++){
        const auto home=base[table+718+match*2],away=base[table+719+match*2];
        if(home>=count||away>=count||home==away){flowPassed=false;break;}
        const unsigned flip=(match+round)&1;
        put32(0x824F2988,teamBank+home*684);put32(0x824F298C,teamBank+away*684);
        put16(0x824A7C90,flip?1:2);put16(0x8253B4C8,flip?2:1);
        PPCContext result{};result.r1.u64=stack+0xFF00;sub_82189038(result,base);
        const auto flags=base[0x824F2983];if((flags&3)!=(2|flip))flowPassed=false;
        base[table+138+match]=flags;++knockoutMatches;
        expectedWinners.insert(flip?away:home);
        if(round==4)champion=get16(teamBank+(flip?away:home)*684);
      }
      if(!flowPassed)break;
      PPCContext advance{};advance.r1.u64=stack+0xFF00;sub_821E2CE0(advance,base);
      flowPassed=round==4?(get16(tournament+2)==2&&get16(tournament+88)==1):get16(tournament+84)==round+1;
      if(round<4){std::set<unsigned> nextTeams;for(unsigned i=0;i<teams/2;i++)nextTeams.insert(base[table+718+i]);flowPassed=flowPassed&&nextTeams==expectedWinners;}
    }
    if(!flowPassed){++flowFailed;++failed;}
    if(flowIndex++)fullFlow<<',';
    fullFlow<<"{\"name\":\""<<f.name<<"\",\"groupMatches\":"<<groupMatches<<",\"firstStatMismatch\":"<<firstStatMismatch<<",\"expectedQualifiers\":"<<expectedQualifiers.size()<<",\"knockoutMatches\":"<<knockoutMatches<<",\"championIdentity\":"<<champion<<",\"passed\":"<<(flowPassed?"true":"false")<<"}";fullFlow.flush();
  }
  fullFlow<<"],\"failed\":"<<flowFailed<<"}\n";fullFlow.close();
  profiles<<"],\"failed\":"<<profileFailed<<"}\n";profiles.close();
  std::memcpy(base+dataAddress,saved.data(),saved.size());
  std::exit(failed?2:0);
}
