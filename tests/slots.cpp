#include "../src/trash.hpp"
#include "../src/preview.hpp"
#include "../src/slots.hpp"
#undef NDEBUG
#include <cassert>
#include <chrono>
#include <set>
#include <iostream>
#include "profile-tests.hpp"
int main() {
    namespace fs = std::filesystem;
    auto root = fs::temp_directory_path() / ("MultiProfile-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 1;
    assert(!slots::select({},1));
    assert(slots::writable(0,R"(C:\Game\)")==R"(C:\Game\)");
    assert(slots::writable(2,R"(C:\Game\)")==R"(C:\Game\MultiProfile/slot-2/)");
    assert(slots::writable(1,"C:/Game")=="C:/Game/MultiProfile/slot-1/");
    assert(slots::read(root)==0 && slots::restartTarget(root,1)==-1);
    // Simulate the paths supplied by iOS, Android and their launchers.
    for (std::string base : {"/app/Documents/save", "/data/data/com.robtopx.geometryjump",
                             "/data/user/0/com.robtopx.geometryjump"}) {
        for (std::string name : {"CCGameManager.dat","CCLocalLevels.dat"}) {
            auto original = base + "/" + name;
            auto routed = slots::mobileRoute(3,original,"/app/Documents/save");
            assert(routed==base+"/MultiProfile/slot-3/"+name);
            assert(slots::mobileRoute(3,routed,"/app/Documents/save")==routed);
            assert(slots::matchesSlot(3,routed,name));
            assert(!slots::matchesSlot(2,routed,name));
            assert(!slots::matchesSlot(3,original,name));
            assert(slots::mobileRoute(0,original,root)==original);
            assert(slots::matchesSlot(3,slots::mobileRoute(3,name,root),name));
        }
    }
    assert(slots::mobileRoute(1,"/other/CCLocalLevels.dat",root)=="/other/CCLocalLevels.dat");
    assert(slots::mobileRoute(1,"custom.dat",root)=="custom.dat");
    std::set<fs::path> paths;
    std::error_code error;
    auto base=root/"MultiProfile";
    fs::create_directory(base);
    for (int n=1;n<=5;n++) fs::create_directory(root/slots::prefix(n));
    assert(slots::list(root,0,error).size()==1 && !error);
    assert(slots::select(root,5) && slots::list(root,0,error).at(1).id==5);
    assert(slots::select(root,0) && slots::list(root,3,error).at(1).id==3);
    // Pending selections survive closing and reopening the picker. The
    // currently running ID is unchanged until the next process starts.
    assert(slots::restartTarget(root,0)==-1 && slots::restartTarget(root,3)==0);
    assert(slots::select(root,2) && slots::restartTarget(root,0)==2);
    assert(slots::select(root,3) && slots::restartTarget(root,0)==3);
    assert(slots::restartTarget(root,slots::read(root))==-1);
    assert(slots::select(root,0) && slots::restartTarget(root,0)==-1);
    assert(slots::writeText(base/"next","99") && slots::restartTarget(root,1)==-1);
    assert(slots::select(root,0));
    using enum slots::SaveResult;
    {
        auto names=root/"ime-test";
        fs::create_directory(names);
        auto korean=std::string("한글프로필");
        std::string full;
        for (int i=0;i<20;++i) full+="한";
        assert(slots::cleanName("  한글프로필  ")==korean);
        assert(slots::cleanName("\u1112\u1161\u11ab\u1100\u1173\u11af")=="한글");
        assert(slots::cleanName("ㄱㅏ 가나다-123")=="ㄱㅏ 가나다-123");
        assert(slots::cleanName("日本語カナかな中文")=="日本語カナかな中文");
        assert(slots::cleanName(full)==full && slots::cleanName(full+"글").empty());
        assert(slots::cleanName(std::string("x\0y",3)).empty());
        for (auto bad: {"<cr>한글","이름/2","이름\n","\xed\xa0\x80","\xe1\x80","\xe1\xff\xfe","\xc0\x80","\xf4\x90\x80\x80"})
            assert(slots::cleanName(bad).empty());
        assert(slots::saveName(names,0,0,korean)==ok && slots::displayName(names,0)==korean);
        assert(slots::saveName(names,0,-1,"한글프로필")==duplicate);
        assert(slots::saveName(names,0,-1,"서브 A")==ok && slots::saveName(names,0,-1,"서브 a")==duplicate);
        assert(slots::saveName(names,0,1,full)==ok && slots::displayName(names,1)==full);
        assert(slots::moveToTrash(names,0,1,full));
        assert(slots::saveName(names,0,-1,full)==ok);
        auto deleted=profileTrash::list(names,error);
        assert(deleted.size()==1 && deleted.front().name==full);
        assert(profileTrash::restore(names,0,deleted.front())==profileTrash::Restore::renamed);
        assert(slots::displayName(names,1)==full.substr(0,54)+"-2");
        std::cout<<"Passed Korean and CJK names, UTF-8 limits, validation, duplicates, trash and restoration checks\n";
    }

    assert(slots::saveName(root,0,-1,"  First  ")==ok);
    assert(slots::displayName(root,1)=="First" && slots::read(root)==0);
    for(int n=0;n<6;n++) {
        assert(slots::select(root,n));
        assert(slots::read(root)==n && slots::ready(root,n));
        auto folder = root / slots::prefix(n);
        auto pathWin = slots::writable(n, "C:/GeometryDash/");
        assert(pathWin=="C:/GeometryDash/"+slots::prefix(n));
        assert(slots::writable(n,pathWin)==pathWin);
        for(auto name: {"CCGameManager.dat","CCLocalLevels.dat"}) {
            auto path = root / slots::route(n,name);
            assert(path==folder/name && paths.insert(path).second);
            assert(slots::route(n,slots::route(n,name))==slots::route(n,name));
            std::ofstream(path)<<n;
        }
        assert(slots::route(n,"CCData.dat")=="CCData.dat");
    }
    assert(!slots::select(root,6) && !slots::select(root,-1));
    for(int n=5;n>=0;n--) {
        assert(slots::select(root,n));
        for(auto name: {"CCGameManager.dat","CCLocalLevels.dat"})
            assert(std::ifstream(root/slots::route(n,name)).get()=='0'+n);
    }
    testModProfiles(root);
    assert(slots::list(root,0,error).size()==6 && !error);
    assert(slots::saveName(root,0,0,"Home")==ok);
    assert(slots::displayName(root,0)=="Home");
    assert(slots::saveName(root,0,3,"FIRST")==duplicate);
    assert(slots::saveName(root,0,-1,"main")==duplicate);
    for (auto name: {"  ","../../abc","abc\n","012345678901234567890"})
        assert(slots::saveName(root,0,-1,name)==invalid);
    assert(slots::saveName(root,0,88,"Missing")==failed);
    for (int n=6;n<=15;n++)
        assert(slots::saveName(root,0,-1,"Alt "+std::to_string(n))==ok);
    auto rows=slots::list(root,0,error);
    assert(!error && rows.size()==16);
    for(int i=0;i<=15;i++) assert(rows.at(i).id==i);
    assert(slots::select(root,12) && slots::read(root)==12);
    assert(slots::saveName(root,12,12,"Player-12")==ok);
    assert(slots::restartTarget(root,1)==12 && slots::restartTarget(root,12)==-1);
    assert(slots::read(root)==12 && slots::list(root,12,error).at(12).name=="Player-12");
    assert(slots::mobileRoute(12,"CCGameManager.dat",root)=="MultiProfile/slot-12/CCGameManager.dat");
    assert(slots::matchesSlot(12,slots::route(12,"CCLocalLevels.dat"),"CCLocalLevels.dat"));
    assert(slots::saveName(root,12,1,"Old Slot")==ok);
    assert(std::ifstream(root/slots::route(1,"CCGameManager.dat")).get()=='1');
    assert(fs::exists(root/slots::prefix(1)/"geode/.initialized"));
    // Previews are independent of both the account label and next launch.
    preview::Info a{"Player_1",4,0x2288ff,0xffffff,0x71aa27,123456,6543,100002,777};
    preview::Info b{"",22,0,0xaaaaaa,-1,0,0,0,0};
    assert(!preview::load(root,0) && !preview::load(root,12));
    assert(preview::save(root,0,a) && preview::save(root,12,b));
    assert(preview::load(root,12)==b && preview::load(root,0)==a);
    assert(slots::saveName(root,12,12,"Other name")==ok);
    assert(slots::select(root,1) && preview::load(root,12)==b);
    auto badPreview=a;
    badPreview.account="bad\nname";
    assert(!preview::save(root,0,badPreview) && preview::load(root,0)==a);
    badPreview=a;
    badPreview.cube=0;
    assert(!preview::save(root,0,badPreview));
    badPreview=a;
    badPreview.primary=0x1000000;
    assert(!preview::save(root,0,badPreview));
    assert(!preview::save(root,99,b) && !preview::load(root,99));
    assert(preview::save(root,0,b) && preview::load(root,0)==b);
    assert(preview::save(root,12,a) && preview::load(root,12)==a);
    assert(slots::read(root)==1 && slots::displayName(root,12)=="Other name");
    for (auto bad: {"", "Name\n1\n", "Name\n1\n2\n3\n-1\n4\n5\n6\n-7\n",
                    "User\n1\n2\n3\n-1\n4\n5\n6\n7\nextra", "User\n2147483649\n2\n3\n-1\n4\n5\n6\n7\n"}) {
        std::ofstream(preview::path(root,12),std::ios::binary)<<bad;
        assert(!preview::load(root,12));
    }
    std::ofstream(preview::path(root,12))<<std::string(700,'a');
    assert(!preview::load(root,12) && preview::save(root,12,a) && preview::load(root,12)==a);
    std::cout<<"Passed preview isolation, account logout, icon, four counters, invalid and oversized data checks\n";
    // Reorder with Main in the middle and a non-maximal ID at the end.
    assert(!slots::reorder(root,12,0,-1) && !slots::reorder(root,12,15,1));
    assert(!slots::reorder(root,12,9,2) && !slots::reorder(root,12,42,-1));
    std::vector<slots::Profile> committed;
    assert(slots::reorder(root,12,0,1,&committed));
    assert(committed==slots::list(root,12,error) && !error);
    assert(!slots::reorder(root,12,42,-1,&committed));
    assert(committed==slots::list(root,12,error) && !error);
    assert(slots::reorder(root,12,15,-1,&committed));
    assert(committed==slots::list(root,12,error) && !error);
    rows=slots::list(root,12,error);
    assert(!error && rows[0].id==1 && rows[1].id==0 && rows.back().id==14);
    assert(slots::saveName(root,12,-1,"New after sort")==ok);
    assert(slots::list(root,12,error).back().id==16);
    assert(slots::read(root)==1 && preview::load(root,12)==a);
    assert(!slots::moveToTrash(root,12,0,"Home"));
    assert(!slots::moveToTrash(root,12,12,"Other name"));
    assert(!slots::moveToTrash(root,12,1,"Old Slot"));
    assert(!slots::moveToTrash(root,12,16,"Wrong name"));
    assert(slots::moveToTrash(root,12,16,"New after sort"));
    assert(!slots::moveToTrash(root,12,16,"New after sort"));
    assert(slots::saveName(root,12,-1,"New after trash")==ok);
    assert(slots::list(root,12,error).back().id==17);
    assert(slots::select(root,12) && slots::moveToTrash(root,12,1,"Old Slot"));
    assert(slots::read(root)==12 && !slots::ready(root,1) && !slots::select(root,1));
    assert(fs::exists(base/"Trash/slot-1/geode/.initialized"));
    assert(std::ifstream(base/"Trash/slot-1/CCGameManager.dat").get()=='1');
    assert(slots::list(root,12,error).front().id==0 && preview::load(root,12)==a);
    fs::rename(base/"Trash/slot-1",base/"slot-1");
    assert(slots::displayName(root,1)=="Old Slot");
    assert(slots::list(root,12,error).front().id==1);
    fs::create_directory(base/"Trash/slot-1");
    assert(!slots::moveToTrash(root,12,1,"Old Slot") && slots::ready(root,1));
    assert(slots::writeText(base/"order.txt","2\n2\nfoo\n80\n3\n"));
    rows=slots::list(root,12,error);
    assert(!error && rows.size()==17 && rows[0].id==2 && rows[1].id==3 && rows[2].id==0);
    std::cout<<"Passed reorder persistence, protected profiles, trash, recovery, ID reservation and invalid order checks\n";
    // Test only the disposable root, never any installed game folder.
    using profileTrash::Restore;
    auto trashRows=profileTrash::list(root,error);
    assert(!error && trashRows.size()==2 && trashRows[1].id==16);
    auto deleted=trashRows[1];
    assert(!profileTrash::erase(root,16,deleted));
    assert(!profileTrash::erase(root,12,{16,"Wrong name"}));
    assert(!profileTrash::erase(root,12,{0,"Main"}));
    assert(profileTrash::restore(root,12,trashRows.front())==Restore::occupied);
    assert(!slots::ready(root,16) && slots::read(root)==12);
    assert(slots::saveName(root,12,17,deleted.name)==ok);
    assert(profileTrash::restore(root,12,deleted)==Restore::renamed);
    assert(slots::displayName(root,16)==deleted.name+"-2" && slots::displayName(root,17)==deleted.name);
    assert(slots::read(root)==12 && !profileTrash::erase(root,12,deleted));
    assert(slots::moveToTrash(root,12,2,slots::displayName(root,2)));
    auto item=profileTrash::list(root,error).at(1);
    assert(item.id==2 && profileTrash::restore(root,12,item)==Restore::ok);
    assert(fs::exists(base/"slot-2/geode/.initialized") && slots::read(root)==12);
    assert(slots::moveToTrash(root,12,2,item.name));
    assert(slots::writeText(base/"next","2") && !profileTrash::erase(root,12,item));
    assert(slots::select(root,12));
    assert(profileTrash::erase(root,12,item) && !profileTrash::erase(root,12,item));
    assert(!fs::exists(base/"Trash/slot-2") && fs::exists(base/"slot-1/geode/.initialized"));
    assert(preview::load(root,12)==a && slots::read(root)==12);
    fs::create_directory(base/"Trash/slot-0004");
    fs::create_directory(base/"Trash/slot-0");
    std::ofstream(base/"Trash/slot-31")<<"unrelated";
    assert(profileTrash::list(root,error).size()==1 && !error);
    std::error_code linkError;
    fs::create_directory_symlink(base/"slot-12",base/"Trash/slot-53",linkError);
    if (!linkError) {
        assert(profileTrash::list(root,error).size()==1);
        assert(!profileTrash::erase(root,0,{53,"Other name"}));
        assert(profileTrash::restore(root,0,{53,"Other name"})==Restore::failed);
        assert(preview::load(root,12)==a);
    }
    assert(profileTrash::erase(root,12,trashRows.front()));
    assert(profileTrash::list(root,error).empty() && !error);
    assert(fs::exists(base/"Trash/slot-0") && fs::exists(base/"Trash/slot-31"));
    std::cout<<"Passed Trash listing, restore, name conflicts, collision protection and permanent deletion checks\n";
    for (auto bad: {"01","-1","1x","1\n","2147483648","12345678901234567890123456789012345"}) {
        std::ofstream(base/"next")<<bad;
        assert(slots::read(root)==0 && slots::restartTarget(root,12)==-1);
    }
    assert(slots::read(root)==0);
    std::error_code ec;
    fs::create_directory_symlink(root,root/"MultiProfile/alias",ec);
    fs::rename(root/"MultiProfile/slot-1",root/"MultiProfile/old");
    if (!ec && fs::is_symlink(root/"MultiProfile/alias")) fs::rename(root/"MultiProfile/alias",root/"MultiProfile/slot-1");
    else std::ofstream(root/"MultiProfile/slot-1")<<"blocked";
    assert(!slots::select(root,1) && !slots::ready(root,1));
    assert(slots::writeText(base/"next","1") && slots::restartTarget(root,0)==-1);
    std::cout<<"Passed pending restart, return to Main, cancel, retarget, reload and invalid target checks\n";
    assert(!preview::save(root,1,a) && !preview::load(root,1));
    assert(slots::select(root,0) && !slots::moveToTrash(root,0,1,"Slot 1"));
    fs::remove_all(root);
    std::cout<<"Passed 16 profiles, legacy folders, creation, renaming, independent save paths, mobile routing, invalid selections and invalid directory checks\n";
}
