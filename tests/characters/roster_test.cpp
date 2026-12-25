#include "../../native/characters/roster.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace mmo;
using namespace mmo::characters;

static void bad_blob(Roster&r,std::string bad){
    auto before=encode(r);assert(!decode(bad,r));assert(encode(r)==before);
}
static std::string replace(std::string s,std::string_view from,std::string_view to){
    const auto at=s.find(from);assert(at!=std::string::npos);s.replace(at,from.size(),to);return s;
}
int main(){
    Roster r;assert(r.active==-1&&valid(r)&&!r.current());
    for(const auto&name:{"Arin","Мирш","Ёжик","Nox-7","Вера 52"})assert(valid_name(name));
    for(const auto&name:{"","-Nox","Nox-"," A","A ","A--B","A  B","../root","CON","NuL","LPT9","foo/bar","a\nb","A_B","\xc0\x80","\xd0","\xf0\x9f\x98\x8a","abcdefghijklmnopqrstu"})assert(!valid_name(name));
    assert(!valid_name("абвгдежзийклмнопрстуф"));
    assert(valid_name("абвгдежзийклмнопрсту"));
    assert(normalized_name("ЁЖ-7")=="ёж-7");
    assert(normalized_name("MIRSH")=="mirsh");
    assert(!r.create(-1,"Arin",Job::warrior));
    assert(!r.create(0,"Arin",Job(4)));
    assert(r.create(0,"Arin",Job::warrior));assert(r.active==0&&r.current()->gold==10);
    assert(!r.create(1,"aRIN",Job::mage));
    assert(r.create(1,"Мирш",Job::mage));assert(!r.create(2,"мИРШ",Job::warrior));
    assert(r.create(2,"Ёжик",Job::ranger));assert(!r.create(3,"ёжик",Job::ranger));
    assert(!r.select(3));
    assert(r.create(3,"Nox-7",Job::greatsword));assert(r.create(4,"Вера 52",Job::mage));
    assert(!r.create(0,"New",Job::warrior)&&!r.create(5,"New",Job::warrior));
    assert(r.select(2)&&r.current()->job==Job::ranger);
    World w(0);auto player=w.people().front();assert(player.id==1&&w.people().size()==1);
    auto pos=player.pos;assert(r.restore(player,w.terrain())&&player.job==Job::ranger&&player.id==1);
    player.level=2;player.xp=19;player.gold=83;player.goods=4;player.hp=64;player.energy=21;
    assert(r.capture(player));assert(r.current()->pos&&distance(*r.current()->pos,pos)<1e-8);
    auto somebody=player;somebody.id=2;somebody.gold=800;
    assert(!r.capture(somebody)&&!r.restore(somebody,w.terrain()));
    assert(r.current()->gold==83);
    auto save=encode(r);assert(!save.empty());
    Roster fresh;assert(decode(save,fresh)&&fresh.active==2&&encode(fresh)==save);
    for(int i=0;i<5;++i){
        assert(fresh.select(i));
        auto hero=w.people().front();assert(fresh.restore(hero,w.terrain()));
        assert(hero.id==1&&hero.gold==(i==2?83:10)&&hero.job==fresh.current()->job);
    }
    assert(fresh.select(2));
    assert(fresh.restore(player,w.terrain())&&player.level==2&&player.xp==19&&player.energy==21&&player.hp==64);
    bad_blob(fresh,replace(save,"SINGLE_ROSTER 2","SINGLE_ROSTER 5"));
    bad_blob(fresh,replace(save,"ACTIVE 2","ACTIVE 5"));
    bad_blob(fresh,replace(save,"SLOT 4","SLOT 3"));
    bad_blob(fresh,replace(save,"\"Ёжик\"","\"ArIn\""));
    bad_blob(fresh,replace(save," 2 19 83 "," 2 19 -1 "));
    bad_blob(fresh,replace(save,"\"Arin\" 0","\"Arin\" 8"));
    bad_blob(fresh,save+" extra");
    bad_blob(fresh,save.substr(0,save.size()-4));
    bad_blob(fresh,replace(save,"\"Arin\"","\"../x\""));
    fresh.slots[2].pos=Vec{1e300,0};assert(!valid(fresh)&&encode(fresh).empty());
    assert(!fresh.restore(player,w.terrain()));
    assert(decode(save,fresh));
    // Positions may be numeric and within bounds but not actually traversable.
    fresh.slots[2].pos=Vec{0,0};assert(valid(fresh));assert(!w.terrain().clear({0,0}));
    assert(!fresh.restore(player,w.terrain())&&player.level==2);
    assert(decode("",fresh)&&fresh.active==-1&&valid(fresh));
    for(auto&s:fresh.slots)assert(!s.occupied);
    std::cout<<"5-slot roster, duplicate names, UTF-8 validation, one Actor.id=1, reopen, transactional corruption: PASS\n";
}
