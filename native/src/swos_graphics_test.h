#pragma once
void SwosPrepareWorldLayout(PPCRegister&,PPCRegister&);
void SwosWorldLayoutBegin(PPCRegister&,PPCRegister&);
void SwosFinishWorldLayout(PPCRegister&);
void SwosMenuLayoutWidth(PPCRegister&);
void SwosMenuLayoutOffset(PPCRegister&);
extern "C" __declspec(dllexport) bool SwosQueryWorldAspect(uint32_t*,uint32_t*);
void SwosValidateAppearanceRules(){swos_wide_configured.store(REXCVAR_GET(swos_world_aspect)>16.0/9.0,std::memory_order_release);if(!REXCVAR_GET(swos_appearance_rules).empty())(void)SwosAppearanceRules();}
void SwosTestGraphicsEngine(rex::Runtime& runtime){
  if(runtime.user_data_root().filename()!="graphics-engine-test")throw std::runtime_error("Graphics test requires isolated data root");
  // The clean source profile has no external data mod to initialize this pointer.
  // Keep the isolated synthetic graphics checks usable with original local data.
  swos_guest_memory=runtime.memory();
  const auto address=swos_guest_memory->SystemHeapAlloc(4096);
  if(!address)throw std::runtime_error("Graphics test allocation failed");
  auto* data=swos_guest_memory->TranslateVirtual<uint8_t*>(address);
  unsigned passed=0;std::vector<std::string> errors;
  const auto check=[&](bool success,const char* name){if(success)++passed;else errors.emplace_back(name);};
  if(REXCVAR_GET(swos_mod)=="2026-27"){
    {
      auto* year=swos_guest_memory->TranslateVirtual<uint8_t*>(0x824F2966);
      const std::array<uint8_t,2> saved={year[0],year[1]};
      for(unsigned legacy:{96u,97u,99u,0u,69u}){
        const unsigned oldYear=1900+legacy+(legacy<96?100:0);
        year[0]=uint8_t(oldYear>>8);year[1]=uint8_t(oldYear);
        PPCRegister raw{},storage{};raw.u64=legacy;storage.u64=0x824F2964;
        SwosCareerCalendar(raw,storage);
        check((unsigned(year[0])<<8|year[1])==oldYear+30,"live-career-header-uses-modern-calendar-year");
        check((raw.u32+1)%100==(oldYear+31)%100,"live-career-header-end-year-matches-next-season");
      }
      year[0]=saved[0];year[1]=saved[1];
    }
    for(unsigned season:{0u,1u,73u,74u}){
      PPCRegister start{},end{};start.s64=1996+season;end.s64=97+season;
      SwosModernSeasonYear(start);SwosModernSeasonYear(end);
      check(start.s64==2026+season,"modern-career-start-year-follows-season-index");
      check(end.u32%100==(2027+season)%100,"modern-career-end-year-rolls-over-century");
    }
    auto* globals=swos_guest_memory->TranslateVirtual<uint8_t*>(0x824F2982);
    auto* list=swos_guest_memory->TranslateVirtual<uint8_t*>(0x82504287);
    std::array<uint8_t,30> savedGlobals;std::copy(globals,globals+30,savedGlobals.begin());
    std::array<uint8_t,6> savedList;std::copy(list,list+6,savedList.begin());
    const uint8_t fixture[]={29,1,29,2,29,0};std::copy(std::begin(fixture),std::end(fixture),list);
    globals[0]=0;globals[1]=3;globals[26]=0x82;globals[27]=0x50;globals[28]=0x42;globals[29]=0x87;
    PPCContext context{};context.lr=0x821722D4;SwosCareerSeedValidate(context.r1);
    check(list[3]==2&&list[1]==1&&list[5]==0,"career-repair-does-not-change-valid-preset-cup");
    list[3]=20;
    context.lr=0x821E05F0;SwosCareerSeedValidate(context.r1);
    check(list[3]==2,"career-missing-portugal-slot-replaced-with-unused-club");
    check(list[1]==1&&list[5]==0,"career-valid-qualifiers-preserved");
    SwosCareerSeedValidate(context.r1);check(list[3]==2,"career-qualifier-repair-idempotent");
    std::copy(savedGlobals.begin(),savedGlobals.end(),globals);std::copy(savedList.begin(),savedList.end(),list);
    auto* area=swos_guest_memory->TranslateVirtual<uint8_t*>(0x82504188);
    std::array<uint8_t,384> savedArea;std::copy(area,area+384,savedArea.begin());
    const uint32_t buffers[]={0x82504188,0x825041D8,0x82504258};
    const uint32_t cups[]={0x824A4E30,0x824A4E80,0x824A4EE8};
    for(unsigned cup=0;cup<3;cup++){
      std::fill(area,area+384,0xA5);
      auto* descriptor=swos_guest_memory->TranslateVirtual<uint8_t*>(buffers[cup]);
      descriptor[0]=uint8_t(cup);descriptor[14]=5;descriptor[15]=36;
      std::array<uint8_t,384> before;std::copy(area,area+384,before.begin());
      const uint32_t inlineList=buffers[cup]+47;
      globals[0]=0;globals[1]=36;
      for(unsigned byte=0;byte<4;byte++)globals[26+byte]=uint8_t(inlineList>>(24-byte*8));
      SwosCareerSeedValidate(context.r1);
      const uint32_t separate=uint32_t(globals[26])<<24|uint32_t(globals[27])<<16|uint32_t(globals[28])<<8|globals[29];
      check(separate!=inlineList,"career-expanded-cup-uses-separate-entrant-storage");
      const auto source=swos_relocated_addresses.at(cups[cup])+47;
      check(!std::memcmp(swos_guest_memory->TranslateVirtual<const uint8_t*>(separate),swos_guest_memory->TranslateVirtual<const uint8_t*>(source),72),"career-imports-all-36-configured-entrants");
      check(!std::memcmp(area,before.data(),384),"career-participant-repair-preserves-neighbouring-descriptors");
    }
    std::copy(savedArea.begin(),savedArea.end(),area);std::copy(savedGlobals.begin(),savedGlobals.end(),globals);
  }
  { const std::map<std::string,SwosAppearanceRule> fixture={{"ROMULO\tRB LEIPZIG",{}},{"HARRY KANE",{}}};
    check(SwosFindAppearanceRule(fixture,"ROMULO","RB LEIPZIG")!=nullptr,"scoped-player-matches-own-team");
    check(SwosFindAppearanceRule(fixture,"ROMULO","OTHER TEAM")==nullptr,"namesake-other-team-untouched");
    check(SwosFindAppearanceRule(fixture,"HARRY KANE","ENGLAND")!=nullptr,"unscoped-player-keeps-national-team-rule");
  }
  if(REXCVAR_GET(swos_club_crests)){
    check(SwosCrestRegistry().size()>=18,"registered-club-crests");
    check(SwosCrestIndex("FC BAYERN M\xDCNCHE")==0,"latin1-bayern-team-key");
    check(SwosCrestIndex("FC BAYERN MUNICH")==swos_crest_missing,"unknown-alias-not-guessed");
    check(SwosCrestIndex("FC SCHALKE 04")==15,"schalke-crest-mapping");
    check(SwosCrestIndex("UNKNOWN TEAM")==swos_crest_missing,"unknown-team-has-no-crest");
    if(SwosCrestRegistry().size()>18)check(SwosCrestIndex("FC ENERGIE COTTB")==35,"crest-index-over-31-survives");
    const auto globals=0x825433C4u;auto* pointers=swos_guest_memory->TranslateVirtual<uint8_t*>(globals);
    std::array<uint8_t,8> savedPointers{};std::memcpy(savedPointers.data(),pointers,8);
    const uint32_t leftTeam=address+1024,rightTeam=address+2048;
    std::memset(data+1024,0,256);std::memset(data+2048,0,256);
    std::memcpy(data+1024+22,"FC BAYERN M\xDCNCHE",16);
    std::memcpy(data+2048+22,"FC SCHALKE 04",13);
    for(unsigned i=0;i<4;i++){pointers[i]=uint8_t(leftTeam>>(24-i*8));pointers[4+i]=uint8_t(rightTeam>>(24-i*8));}
    SwosUpdateClubCrests(0);const auto frame=swos_crest_frame.load();
    check((frame&2047)==0&&((frame>>11)&2047)==15,"guest-team-pointers-select-correct-crest-pair");
    check(frame!=0&&SwosReplayClock()-(frame>>22)<1000,"match-draw-publishes-fresh-crest-frame");
    SwosUpdateClubCrests(32);check(swos_crest_frame.load()==frame,"invalid-player-slot-cannot-publish-crests");
    std::memcpy(pointers,savedPointers.data(),8);swos_crest_frame.store(0);
    check(!std::memcmp(pointers,savedPointers.data(),8),"guest-team-pointers-restored-after-test");
  }
  if(REXCVAR_GET(swos_menu_crests)){
    if(std::filesystem::exists(SwosCrestRoot()/"competitions.tsv")){
      check(SwosCompetitionLogoIndex("UEFA Champions League")==96,"champions-league-menu-logo");
      check(SwosCompetitionLogoIndex("UEFA Europa League - Europe")==97,"europa-league-menu-logo");
      check(SwosCompetitionLogoIndex("UEFA Conference League")==98,"conference-league-menu-logo");
      check(SwosCompetitionLogoIndex("SERIE A ENILIVE")==99,"serie-a-menu-logo");
      check(SwosCompetitionLogoIndex("SERIE AB")==swos_crest_missing,"similar-competition-name-does-not-match");
    }
    constexpr uint32_t fixture=0x82580000,text=fixture+64,teams=fixture+128;
    auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
    auto* a0=swos_guest_memory->TranslateVirtual<uint8_t*>(0x824F2984);
    std::array<uint8_t,1536> saved{};std::copy_n(memory,saved.size(),saved.begin());
    const std::array<uint8_t,4> savedA0={a0[0],a0[1],a0[2],a0[3]};
    const auto left=swos_menu_crest_left.load(),right=swos_menu_crest_right.load();
    auto* count=swos_guest_memory->TranslateVirtual<uint8_t*>(0x82509E4C);
    auto* pointer=swos_guest_memory->TranslateVirtual<uint8_t*>(0x824AF270);
    const std::array<uint8_t,2> savedCount={count[0],count[1]};
    const std::array<uint8_t,4> savedPointer={pointer[0],pointer[1],pointer[2],pointer[3]};
    std::fill_n(memory,saved.size(),0);memory[35]=2;memory[31]=10;
    memory[44]=0x10;memory[45]=0x04; // callback 4100
    std::memcpy(memory+64,"FC SCHALKE 04",14);
    for(unsigned i=0;i<4;i++)a0[i]=uint8_t(text>>(24-i*8));
    for(unsigned i=0;i<4;i++)pointer[i]=uint8_t(teams>>(24-i*8));
    count[0]=0;count[1]=1;
    std::memcpy(memory+128+5,"FC SCHALKE 04",14);
    std::memcpy(memory+128+684+5,"FC BAYERN M\xDCNCHE",16);
    PPCRegister entry;entry.u64=fixture;SwosMenuCrestText(entry);
    check(swos_menu_crest_left.load()&&(swos_menu_crest_left.load()&2047)==15,"first-selection-visible-in-computer-mode");
    check(swos_menu_crest_right.load()==0,"one-selected-club-has-no-phantom-opponent");
    memory[31]=11;SwosMenuCrestText(entry);
    check((swos_menu_crest_left.load()&2047)==15,"player-coach-keeps-selection-side");
    memory[31]=13;count[1]=2;SwosMenuCrestText(entry);
    check(swos_menu_crest_right.load()&&(swos_menu_crest_right.load()&2047)==0,"second-selected-club-is-right-regardless-of-mode");
    memory[31]=9;count[1]=0;SwosMenuCrestText(entry);
    check(!swos_menu_crest_left.load()&&!swos_menu_crest_right.load(),"deselection-clears-both-badges");
    // 9476: View Selected Teams uses the same file records but leaves removed
    // entries in place with control byte zero until returning to its parent.
    memory[44]=0x25;memory[45]=0x04;count[1]=2;
    memory[128+4]=1;memory[128+684+4]=2;SwosMenuCrestText(entry);
    check(swos_menu_crest_left.load()&&(swos_menu_crest_left.load()&2047)==15&&swos_menu_crest_right.load()&&(swos_menu_crest_right.load()&2047)==0,"selected-teams-overview-preserves-both-club-sides");
    memory[128+4]=0;SwosMenuCrestText(entry);
    check(swos_menu_crest_left.load()&&(swos_menu_crest_left.load()&2047)==0&&!swos_menu_crest_right.load(),"overview-deselection-removes-crest-and-compacts-visible-sides");
    memory[128+684+4]=0;SwosMenuCrestText(entry);
    check(!swos_menu_crest_left.load()&&!swos_menu_crest_right.load(),"empty-selected-teams-overview-clears-crests");
    memory[128+4]=4;SwosMenuCrestText(entry);
    check(!swos_menu_crest_left.load()&&!swos_menu_crest_right.load(),"invalid-team-control-does-not-create-overview-crest");
    memory[44]=0x10;
    memory[45]=0;memory[31]=10;count[1]=2;SwosMenuCrestText(entry);
    check(!swos_menu_crest_left.load()&&!swos_menu_crest_right.load(),"league-row-colour-and-stale-team-text-cannot-publish-club");
    memory[45]=4;pointer[0]=0;pointer[1]=0;pointer[2]=0;pointer[3]=1;SwosMenuCrestText(entry);
    check(!swos_menu_crest_left.load()&&!swos_menu_crest_right.load(),"invalid-selected-buffer-is-ignored");
    const auto previous=swos_menu_crest_left.load();memory[5]=1;SwosMenuCrestText(entry);
    check(swos_menu_crest_left.load()==previous,"invisible-menu-item-does-not-publish");
    entry.u64=0;SwosMenuCrestText(entry);
    check(swos_menu_crest_left.load()==previous,"invalid-menu-pointer-is-ignored");
    std::copy(saved.begin(),saved.end(),memory);std::copy(savedA0.begin(),savedA0.end(),a0);
    std::copy(savedCount.begin(),savedCount.end(),count);std::copy(savedPointer.begin(),savedPointer.end(),pointer);
    swos_menu_crest_left.store(left);swos_menu_crest_right.store(right);
    check(!std::memcmp(memory,saved.data(),saved.size()),"menu-test-restores-guest-memory");
  }
  if(REXCVAR_GET(swos_menu_crests)){
    constexpr uint32_t fixture=0x82581000;
    auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
    std::array<uint8_t,4096> saved{};std::copy_n(memory,saved.size(),saved.begin());
    const auto previous=swos_menu_fixture.load();std::fill_n(memory,saved.size(),0);
    const auto put32=[](uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(24-8*i));};
    for(unsigned i=0;i<16;i++){memory[i*56+3]=uint8_t(i);memory[i*56+35]=2;}
    std::memcpy(memory+2000,"FC SCHALKE 04 ",15);
    std::memcpy(memory+2100," FC BAYERN M\xDCNCHE",17);
    std::memcpy(memory+2200,"V",2);
    put32(memory+2*56+38,fixture+2000);put32(memory+3*56+38,fixture+2200);put32(memory+4*56+38,fixture+2100);
    memory[2*56+25]=137;memory[3*56+21]=142;memory[4*56+21]=167;memory[4*56+25]=137;
    check(SwosMenuFixtureCrests(fixture+2*56),"versus-layout-detected-from-actual-pair-fields");
    auto frame=swos_menu_fixture.load();check((frame&2047)==15&&((frame>>11)&2047)==0,"versus-crests-trim-name-padding-and-preserve-sides");
    put32(memory+2*56+38,fixture+2100);put32(memory+4*56+38,fixture+2000);SwosMenuFixtureCrests(fixture+4*56);
    frame=swos_menu_fixture.load();check((frame&2047)==0&&((frame>>11)&2047)==15,"swapped-fixture-updates-both-crests");
    memory[2200]='X';check(!SwosMenuFixtureCrests(fixture+2*56),"unrelated-two-name-menu-is-not-a-fixture");memory[2200]='V';
    memory[4*56+5]=1;check(!SwosMenuFixtureCrests(fixture+2*56),"hidden-opponent-does-not-publish-fixture");memory[4*56+5]=0;
    memory[2*56+45]=1;check(!SwosMenuFixtureCrests(fixture+2*56),"selectable-club-row-cannot-masquerade-as-versus");
    memory[2200]='-';put32(memory+11*56+38,fixture+2200);put32(memory+12*56+38,fixture+2000);put32(memory+13*56+38,fixture+2100);
    memory[14*56+35]=6;memory[15*56+35]=6;
    check(SwosMenuFixtureCrests(fixture+12*56),"competition-fixture-layout-detected");
    frame=swos_menu_fixture.load();check((frame&2047)==15&&((frame>>11)&2047)==0,"competition-fixture-uses-home-and-away-names");
    memory[15*56+35]=2;check(!SwosMenuFixtureCrests(fixture+13*56),"missing-result-field-rejects-unrelated-overview");
    check(!SwosMenuFixtureCrests(0),"invalid-fixture-pointer-rejected");
    std::copy(saved.begin(),saved.end(),memory);swos_menu_fixture.store(previous);
    check(!std::memcmp(memory,saved.data(),saved.size()),"fixture-test-restores-guest-memory");
  }
  if(REXCVAR_GET(swos_menu_crests)){
    constexpr uint32_t fixture=0x82582000;
    auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
    std::array<uint8_t,1024> saved{};std::copy_n(memory,saved.size(),saved.begin());
    const auto previous=swos_menu_lineup.load();std::fill_n(memory,saved.size(),0);
    const auto put32=[](uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(24-8*i));};
    for(unsigned i=0;i<6;i++){memory[i*56+3]=uint8_t(i);memory[i*56+35]=2;}
    std::memcpy(memory+512,"FC SCHALKE 04",14);std::memcpy(memory+600,"COACH:**",9);std::memcpy(memory+650,"USE MATCH TEAM",15);
    put32(memory+56+38,fixture+512);put32(memory+3*56+38,fixture+600);put32(memory+5*56+38,fixture+650);
    check(SwosMenuLineupCrest(fixture+56)&&(swos_menu_lineup.load()&2047)==15,"lineup-crest-uses-visible-team-header");
    std::memset(memory+512,0,24);std::memcpy(memory+512,"FC BAYERN M\xDCNCHE",16);SwosMenuLineupCrest(fixture+56);
    check((swos_menu_lineup.load()&2047)==0,"viewing-opponent-updates-lineup-crest");
    memory[56+5]=1;check(!SwosMenuLineupCrest(fixture+56),"hidden-lineup-title-is-ignored");memory[56+5]=0;
    memory[650]='X';check(!SwosMenuLineupCrest(fixture+56),"unrelated-menu-header-does-not-trigger-lineup-crest");
    check(!SwosMenuLineupCrest(0),"invalid-lineup-pointer-is-ignored");
    std::copy(saved.begin(),saved.end(),memory);swos_menu_lineup.store(previous);
    check(!std::memcmp(memory,saved.data(),saved.size()),"lineup-test-restores-guest-memory");
  }
  if(REXCVAR_GET(swos_menu_crests)){
    constexpr uint32_t fixture=0x82583000;
    auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
    std::array<uint8_t,4096> saved{};std::copy_n(memory,saved.size(),saved.begin());
    const auto previous=swos_menu_table_rows[100].load();std::fill_n(memory,saved.size(),0);
    const auto put32=[](uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(24-8*i));};
    for(unsigned i=0;i<40;i++){memory[i*56+3]=uint8_t(i);memory[i*56+35]=2;}
    memory[31*56+35]=6;memory[31*56+39]=3;
    for(unsigned i=33;i<40;i++)memory[i*56+35]=6;
    memory[32*56+23]=100;
    std::memcpy(memory+3000,"PL*",4);std::memcpy(memory+3100,"PTS",4);std::memcpy(memory+3200,"FC SCHALKE 04",14);
    put32(memory+24*56+38,fixture+3000);put32(memory+30*56+38,fixture+3100);put32(memory+32*56+38,fixture+3200);
    check(SwosMenuTableCrest(fixture+32*56),"standings-row-recognized-by-statistics-layout");
    auto frame=swos_menu_table_rows[100].load();check((frame&2047)==15&&((frame>>11)&127)==3,"standings-crest-keeps-actual-table-rank");
    std::memset(memory+3200,0,24);std::memcpy(memory+3200,"FC BAYERN M\xDCNCHE",16);memory[31*56+39]=2;SwosMenuTableCrest(fixture+32*56);
    frame=swos_menu_table_rows[100].load();check((frame&2047)==0&&((frame>>11)&127)==2,"reused-table-row-updates-club-and-rank");
    memory[31*56+39]=0;check(!SwosMenuTableCrest(fixture+32*56),"zero-rank-is-not-a-club-table-row");memory[31*56+39]=2;
    memory[3100]='X';check(!SwosMenuTableCrest(fixture+32*56),"unrelated-numeric-menu-rejected");memory[3100]='P';
    memory[32*56+5]=1;check(!SwosMenuTableCrest(fixture+32*56),"hidden-table-name-is-ignored");
    check(!SwosMenuTableCrest(0),"invalid-table-pointer-is-ignored");
    std::copy(saved.begin(),saved.end(),memory);swos_menu_table_rows[100].store(previous);
    check(!std::memcmp(memory,saved.data(),saved.size()),"table-test-restores-guest-memory");
  }
  if(REXCVAR_GET(swos_menu_crests)){
    {
      constexpr uint32_t fixture=0x82586000;
      auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
      std::array<uint8_t,4096> saved{};std::copy_n(memory,saved.size(),saved.begin());
      std::array<uint64_t,6> previous{};for(unsigned i=0;i<6;i++)previous[i]=swos_menu_cup_rows[i].load();
      std::fill_n(memory,saved.size(),0);
      const auto put16=[](uint8_t* p,unsigned v){p[0]=uint8_t(v>>8);p[1]=uint8_t(v);};
      const auto put32=[](uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(24-i*8));};
      std::memcpy(memory+3800,"FC SCHALKE 04",14);std::memcpy(memory+3840,"FC BAYERN M\xDCNCHE",17);
      for(unsigned row=0;row<6;row++){
        const unsigned n=18+8*row;auto* b=memory+n*56;
        for(unsigned i=0;i<8;i++){put16(b+i*56+2,n+i);put16(b+i*56+34,2);}
        put16(b+20,152);put16(b+56+20,135);put16(b+3*56+20,169);
        put16(b+56+36,0x4000);put16(b+3*56+36,0x8000);
        put16(b+5*56+34,6);put16(b+6*56+34,6);
        put32(b+56+38,fixture+3800);put32(b+3*56+38,fixture+3840);
        check(SwosMenuCupRowCrests(fixture+(n+1)*56),("cup-fixture-row-recognized-"+std::to_string(row)).c_str());
        const auto value=swos_menu_cup_rows[row].load();
        check((value&2047)==15&&((value>>11)&2047)==0,("cup-fixture-row-home-away-order-"+std::to_string(row)).c_str());
      }
      const auto first=swos_menu_cup_rows[0].load();
      check(!SwosMenuCupRowCrests(fixture+20*56)&&swos_menu_cup_rows[0].load()==first,"second-leg-does-not-overwrite-first-leg-badges");
      memory[21*56+5]=1;check(!SwosMenuCupRowCrests(fixture+19*56),"hidden-cup-opponent-is-not-published");memory[21*56+5]=0;
      memory[23*56+35]=2;check(!SwosMenuCupRowCrests(fixture+19*56),"unrelated-name-columns-without-score-layout-are-rejected");memory[23*56+35]=6;
      std::memcpy(memory+3800,"UNKNOWN CLUB",13);SwosMenuCupRowCrests(fixture+19*56);
      check((swos_menu_cup_rows[0].load()&2047)==swos_crest_missing,"unknown-cup-club-has-no-guessed-crest");
      check(!SwosMenuCupRowCrests(0),"invalid-cup-fixture-pointer-rejected");
      std::copy(saved.begin(),saved.end(),memory);for(unsigned i=0;i<6;i++)swos_menu_cup_rows[i].store(previous[i]);
      check(!std::memcmp(memory,saved.data(),saved.size()),"cup-fixture-test-restores-guest-memory");
    }
    const bool active=swos_menu_overlay_active.load(),drawing=swos_menu_drawing;
    const std::array<uint64_t,6> saved={swos_menu_crest_left.load(),swos_menu_crest_right.load(),swos_menu_competition.load(),swos_menu_fixture.load(),swos_menu_lineup.load(),swos_crest_frame.load()};
    std::array<uint64_t,256> rows{};for(unsigned i=0;i<rows.size();i++)rows[i]=swos_menu_table_rows[i].load();
    std::array<uint64_t,6> cupRows{};for(unsigned i=0;i<6;i++)cupRows[i]=swos_menu_cup_rows[i].load();
    swos_menu_cup_rows[0].store(123);
    SwosMenuOverlayBegin();check(!swos_menu_cup_rows[0].load(),"replacement-menu-clears-old-cup-fixtures");
    check(swos_menu_overlay_active.load()&&!swos_menu_crest_left.load()&&!swos_menu_fixture.load(),"menu-redraw-starts-a-clean-overlay-scene");
    const auto old=(uint64_t(1)<<11)|15;swos_menu_crest_left.store(old);
    check(SwosMenuOverlayVisible(old),"static-menu-crest-does-not-expire-after-250ms");
    swos_menu_table_rows[100].store((uint64_t(1)<<18)|(3u<<11)|15);
    check(SwosMenuOverlayVisible(swos_menu_table_rows[100].load()),"static-table-crest-persists-without-text-redraw");
    check(!SwosMenuOverlayVisible(0),"empty-menu-entry-remains-hidden");
    SwosMenuOverlayEnd();check(!SwosMenuOverlayVisible(old),"leaving-menu-hides-persistent-crests");
    SwosMenuOverlayBegin();check(!swos_menu_crest_left.load()&&!swos_menu_table_rows[100].load(),"next-menu-clears-previous-clubs-and-table-rows");
    swos_menu_fixture.store((SwosReplayClock()<<22)|15);
    SwosUpdateClubCrests(0);
    check(swos_menu_overlay_active.load()&&swos_menu_fixture.load()&&!swos_crest_frame.load(),"mini-players-inside-menu-do-not-hide-matchup-crests");
    SwosMenuDrawComplete();check(swos_menu_overlay_active.load()&&!swos_menu_drawing,"finishing-menu-draw-preserves-static-logos");
    for(unsigned i=0;i<32;i++)SwosUpdateClubCrests(i);
    check(swos_menu_overlay_active.load()&&swos_menu_fixture.load()&&!swos_crest_frame.load(),"animated-mini-players-after-menu-draw-preserve-matchup-crests");
    const auto displayedFixture=swos_menu_fixture.load();
    SwosMenuUnpackBegin();SwosMenuUnpackBegin();
    check(SwosMenuOverlayVisible(displayedFixture)&&swos_menu_fixture.load()==displayedFixture,"preparing-next-menu-preserves-still-displayed-roster-crests");
    SwosMatchSceneBegin();check(!swos_menu_overlay_active.load(),"actual-match-loop-hides-menu-logos");
    SwosUpdateClubCrests(0);check(swos_crest_frame.load()!=0,"actual-match-loop-enables-match-crests");
    swos_menu_crest_left.store(saved[0]);swos_menu_crest_right.store(saved[1]);swos_menu_competition.store(saved[2]);swos_menu_fixture.store(saved[3]);swos_menu_lineup.store(saved[4]);swos_crest_frame.store(saved[5]);
    for(unsigned i=0;i<rows.size();i++)swos_menu_table_rows[i].store(rows[i]);for(unsigned i=0;i<6;i++)swos_menu_cup_rows[i].store(cupRows[i]);swos_menu_overlay_active.store(active);swos_menu_drawing=drawing;
  }
  if(REXCVAR_GET(swos_menu_crests)&&std::filesystem::exists(SwosCrestRoot()/"competitions.tsv")){
    constexpr uint32_t fixture=0x82585000;
    auto* memory=swos_guest_memory->TranslateVirtual<uint8_t*>(fixture);
    auto* a0=swos_guest_memory->TranslateVirtual<uint8_t*>(0x824F2984);
    std::array<uint8_t,256> saved{};std::copy_n(memory,saved.size(),saved.begin());
    const std::array<uint8_t,4> savedA0={a0[0],a0[1],a0[2],a0[3]};const auto previous=swos_menu_competition.load();
    const auto put32=[](uint8_t* p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=uint8_t(v>>(24-i*8));};
    std::fill_n(memory,saved.size(),0);memory[35]=2;put32(memory+38,fixture+128);put32(a0,fixture+200);
    std::strcpy(reinterpret_cast<char*>(memory+128),"UEFA CHAMPIONS LEAGUE");std::strcpy(reinterpret_cast<char*>(memory+200),"NOT A COMPETITION");
    PPCRegister entry;entry.u64=fixture;SwosMenuCrestText(entry);
    check((swos_menu_competition.load()&2047)==96,"competition-logo-reads-own-text-despite-stale-A0");
    std::strcpy(reinterpret_cast<char*>(memory+128),"UEFA EUROPA LEAGUE");SwosMenuCrestText(entry);
    check((swos_menu_competition.load()&2047)==97,"competition-change-uses-current-entry-pointer");
    memory[35]=4;std::strcpy(reinterpret_cast<char*>(memory+200),"UEFA CONFERENCE LEAGUE");SwosMenuCrestText(entry);
    check((swos_menu_competition.load()&2047)==98,"string-table-competition-retains-resolved-text-support");
    check(SwosCompetitionLogoIndex("UEFA CHAMPIONS LEAGUE***** ")==96,"competition-logo-ignores-classic-padding");
    if(SwosCompetitionLogoIndex("BUNDESLIGA")!=swos_crest_missing){
      check(SwosCompetitionLogoIndex("BUNDESLIGA")==118,"bundesliga-league-logo");
      check(SwosCompetitionLogoIndex("2. BUNDESLIGA")==119,"second-bundesliga-does-not-use-first-league-logo");
      check(SwosCompetitionLogoIndex("PREMIER LEAGUE")==120,"premier-league-logo");
      check(SwosCompetitionLogoIndex("LA LIGA")==121,"spanish-league-logo");
      check(SwosCompetitionLogoIndex("LIGUE 1")==122,"french-league-logo");
      auto* selected=swos_guest_memory->TranslateVirtual<uint8_t*>(0x8253DE9C);const std::array<uint8_t,4> savedSelected={selected[0],selected[1],selected[2],selected[3]};
      put32(selected,fixture);memory[35]=2;std::memcpy(memory+128,"BUNDESLIGA",11);SwosMenuSelectedLogo();
      check((swos_menu_competition.load()&2047)==118,"focused-league-overrides-other-drawn-league-labels");
      std::memcpy(memory+128,"2. BUNDESLIGA",14);SwosMenuSelectedLogo();
      check((swos_menu_competition.load()&2047)==119,"moving-league-focus-updates-its-logo");
      std::copy(savedSelected.begin(),savedSelected.end(),selected);
    }
    std::copy(saved.begin(),saved.end(),memory);std::copy(savedA0.begin(),savedA0.end(),a0);swos_menu_competition.store(previous);
    check(!std::memcmp(memory,saved.data(),saved.size()),"competition-text-test-restores-guest-memory");
  }
  const auto brown=SwosAppearanceHsl({220,150,85});
  check(std::abs(brown[0]-(0.080246914f-0.00195f))<0.00001f&&std::abs(brown[1]-(0.658536585f-0.00195f))<0.00001f&&std::abs(brown[2]-0.598039216f)<0.00001f,"confirmed-brown-hsl");
  check(!SwosParseAppearanceRgb("keep"),"keep-is-not-a-colour");
  const auto rgb=SwosParseAppearanceRgb("F4C09C");check(rgb&&rgb->r==244&&rgb->g==192&&rgb->b==156,"rgb-channel-order");
  for(const auto* bad:{"ff00","FF00GG","1234567","-12345"}){bool rejected=false;try{(void)SwosParseAppearanceRgb(bad);}catch(const std::runtime_error&){rejected=true;}check(rejected,"malformed-rgb-rejected");}
  for(const auto c:{SwosRgb{0,0,0},SwosRgb{255,255,255},SwosRgb{255,0,0},SwosRgb{0,255,0},SwosRgb{0,0,255}}){const auto values=SwosAppearanceHsl(c);check(std::all_of(values.begin(),values.end(),[](float f){return std::isfinite(f);}),"finite-hsl-extremes");}
  std::array<uint8_t,256> original{};for(unsigned i=0;i<original.size();i++)original[i]=uint8_t(i*37+11);
  const auto* previous=swos_current_appearance;
  const SwosAppearanceRule fixtures[]={{{SwosRgb{220,150,85}},std::nullopt,false},{std::nullopt,{SwosRgb{244,192,156}},false},{std::nullopt,std::nullopt,true},{{SwosRgb{8,6,5}},{SwosRgb{98,63,43}},true}};
  for(unsigned fixture=0;fixture<4;fixture++){
    std::copy(original.begin(),original.end(),data);swos_current_appearance=&fixtures[fixture];SwosApplyAppearanceRule(address);
    bool untouched=true;for(unsigned i=0;i<256;i++){const auto slot=i/16,channel=i%16;const bool allowed=channel<12&&((fixtures[fixture].skin&&slot>=4&&slot<=6)||((fixtures[fixture].hair||fixtures[fixture].bald)&&(slot==9||slot==12||slot==13)));if(!allowed&&data[i]!=original[i])untouched=false;}
    check(untouched,"only-authorized-xyz-entries-change");
    if(fixtures[fixture].bald)check(!std::memcmp(data+13*16,data+6*16,12)&&!std::memcmp(data+9*16,data+6*16,12)&&!std::memcmp(data+12*16,data+5*16,12),"shaved-head-inherits-player-skin");
    const std::array<uint8_t,256> once=[&]{std::array<uint8_t,256> a;std::copy(data,data+256,a.begin());return a;}();SwosApplyAppearanceRule(address);check(!std::memcmp(data,once.data(),256),"palette-application-idempotent");
  }
  std::copy(original.begin(),original.end(),data);swos_current_appearance=nullptr;SwosApplyAppearanceRule(address);check(!std::memcmp(data,original.data(),256),"unmatched-players-untouched");swos_current_appearance=previous;
  if(REXCVAR_GET(swos_world_aspect)>16.0/9.0){
    const bool savedPrepared=swos_wide_scene_prepared.load();
    const auto savedStamp=swos_wide_scene_stamp.load(),savedAspect=swos_wide_aspect.load();
    PPCContext context{};context.r31.u64=address;context.f29.f64=455.111111;context.f30.f64=256.0;
    data[1288]=0;SwosPrepareWorldLayout(context.r1,context.r31);check(std::abs(context.f29.f64-455.111111)<0.001,"classic-layout-not-widened");
    data[1288]=1;SwosPrepareWorldLayout(context.r1,context.r31);const float expected=256.0f*float(REXCVAR_GET(swos_world_aspect));
    check(std::abs(context.f29.f64-expected)<0.001&&context.f30.f64==256.0,"shared-layout-horizontal-fov-only");
    SwosPrepareWorldLayout(context.r1,context.r31);check(std::abs(context.f29.f64-expected)<0.001,"world-layout-idempotent");
    for(float factor:{1.0f,1.1f}){
      PPCRegister width{},offset{};width.f64=expected*factor;offset.f64=(expected*factor-320.0f)*0.5f;
      SwosMenuLayoutWidth(width);SwosMenuLayoutOffset(offset);
      check(std::abs(width.f64-455.111111f*factor)<0.01,"menu-constructor-original-width");
      check(std::abs(offset.f64-(455.111111f*factor-320.0f)*0.5f)<0.01,"menu-constructor-original-offset");
    }
    check(std::abs(context.f29.f64-expected)<0.001,"world-width-remains-wide");
    SwosFinishWorldLayout(context.r31);
    PPCRegister inactive{};inactive.f64=expected;SwosMenuLayoutWidth(inactive);check(inactive.f64==expected,"menu-hook-inactive-outside-constructor");
    swos_wide_scene_stamp.store(0);uint32_t w=0,h=0;check(!SwosQueryWorldAspect(&w,&h)&&w==1280&&h==720,"menu-keeps-original-presentation");
    swos_wide_scene_stamp.store(SwosReplayClock());check(SwosQueryWorldAspect(&w,&h)&&w==uint32_t(std::lround(REXCVAR_GET(swos_world_aspect)*720.0))&&h==720,"live-world-aspect-callback");
    swos_wide_scene_stamp.store(SwosReplayClock()-1000);check(!SwosQueryWorldAspect(&w,&h),"paused-world-aspect-expires");
    SwosWorldLayoutBegin(context.r3,context.r4);check(!swos_wide_scene_prepared.load(),"new-menu-clears-world-layout");
    swos_wide_scene_prepared.store(savedPrepared);swos_wide_scene_stamp.store(savedStamp);swos_wide_aspect.store(savedAspect);
  }
  std::filesystem::create_directories(runtime.user_data_root());std::ofstream report(runtime.user_data_root()/"graphics-palette.json");
  report<<"{\"passed\":"<<passed<<",\"failed\":"<<errors.size()<<",\"modifiedRosterBytes\":false,\"visualVerification\":false,\"errors\":[";for(size_t i=0;i<errors.size();i++){if(i)report<<',';report<<'\"'<<errors[i]<<'\"';}report<<"]}\n";report.close();
  REXLOG_INFO("SWOS graphics palette self-test: {} passed, {} failed",passed,errors.size());std::exit(errors.empty()?0:2);
}
