#include "classes.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <set>
#include <cstring>
using namespace mmo::combat;
int main(){
    std::set<SkillId> ids;
    constexpr int gates[]={1,1,5,10,25};
    for(uint8_t j=0;j<4;++j) {
        const auto* list=class_skill_ids(j);
        assert(list&&list->size()==5);
        for(size_t n=0;n<list->size();++n) {
            SkillId id=(*list)[n];
            assert(id==uint32_t(j+1)*100+n+1);
            assert(ids.insert(id).second);
            const auto* s=class_skill(id);
            const auto* a=class_ability(id);
            assert(s&&a&&a==&s->ability&&a->job==j&&a->level==gates[n]);
            assert(std::strlen(s->name_ru)>0&&std::strlen(s->detail_ru)>0);
            assert(a->max_targets==1&&a->radius_centi==0&&a->range_centi>=0&&a->range_centi<=600);
            assert(a->cost_bp>0&&a->cost_bp<=2000&&a->gcd_ticks==8);
            assert(a->cast_ticks<a->cooldown_ticks);
            assert(a->interruptible==(a->cast_ticks>0));
            assert(!class_skill_unlocked(j,0,id)&&!class_skill_unlocked(j,101,id));
            assert(class_skill_unlocked(j,100,id)&&class_skill_unlocked(j,a->level,id));
            assert(!class_skill_unlocked(j,a->level-1,id));
            assert(!class_skill_unlocked(uint8_t((j+1)%4),100,id));
        }
    }
    assert(ids.size()==20);
    assert(!class_skill_ids(255)&&!class_skill_ids(4));
    assert(!class_ability(0)&&!class_ability(106)&&!class_ability(1001));
    assert(!class_auto(255));
    assert(class_auto(0)->interval_ticks==14&&class_auto(0)->windup_ticks==3);
    assert(class_auto(1)->interval_ticks==15&&class_auto(1)->windup_ticks==5);
    assert(class_auto(2)->interval_ticks==17&&class_auto(2)->windup_ticks==7&&class_auto(2)->damage_bp==9000);
    auto guard=class_ability(102);assert(guard->target==TargetMode::self&&guard->effect==EffectKind::guard&&guard->effect_bp==3500&&guard->moving_cast);
    auto bash=class_ability(104);assert(bash->effect==EffectKind::interrupt&&bash->second_effect==EffectKind::slow&&bash->second_ticks==20);
    assert(class_ability(202)->effect==EffectKind::slow&&class_ability(202)->effect_bp==2500);
    assert(class_ability(203)->effect==EffectKind::vulnerability);
    auto ward=class_ability(302);assert(ward->target==TargetMode::friendly&&ward->effect==EffectKind::shield&&ward->effect_bp==2000);
    auto heal=class_ability(303);assert(heal->target==TargetMode::friendly&&heal->heal_bp==16000&&heal->damage_bp==0);
    assert(class_auto(3)->interval_ticks==20&&class_auto(3)->windup_ticks==7&&class_auto(3)->damage_bp==11000);
    assert(class_ability(404)->execute_below_bp==3500&&class_ability(404)->execute_damage_bp==23000);
    assert(class_ability(402)->effect==EffectKind::dot&&class_ability(405)->effect==EffectKind::interrupt);
    assert(class_ability(304)->effect==EffectKind::root&&class_ability(304)->effect_ticks==15);
    auto cover=class_ability(105);assert(cover->target==TargetMode::friendly&&cover->effect==EffectKind::guard&&cover->effect_ticks==40&&cover->effect_bp==2000);
    auto dodge=class_ability(205);assert(dodge->target==TargetMode::self&&dodge->effect==EffectKind::guard_once&&dodge->effect_ticks==30&&dodge->effect_bp==4000);
    auto cleanse=class_ability(305);assert(cleanse->target==TargetMode::friendly&&cleanse->effect==EffectKind::cleanse_one&&cleanse->cast_ticks==5);

    assert(xp_to_next(0)==0&&xp_to_next(101)==0&&xp_to_next(100)==0);
    int64_t total=0;
    for(int l=1;l<100;++l) {
        if(l<10)assert(xp_to_next(l)==60*l);
        if(l>1)assert(xp_to_next(l)>xp_to_next(l-1));
        total+=xp_to_next(l);
    }
    const auto n=add_experience(1,59,1);
    assert(n.valid&&n.level==2&&n.xp==0&&n.credited==1&&n.levels_gained==1);
    const auto several=add_experience(1,0,60+120+17);
    assert(several.valid&&several.level==3&&several.xp==17&&several.levels_gained==2);
    const auto cap=add_experience(99,xp_to_next(99)-1,std::numeric_limits<int64_t>::max());
    assert(cap.valid&&cap.level==100&&cap.xp==0&&cap.credited==1);
    const auto legacy_cap=add_experience(100,5999,15);
    assert(legacy_cap.valid&&legacy_cap.level==100&&legacy_cap.xp==0&&legacy_cap.credited==0);
    assert(!add_experience(0,0,10).valid&&!add_experience(1,-1,10).valid);
    assert(!add_experience(1,60,10).valid&&!add_experience(1,0,-1).valid);
    const auto all=add_experience(1,0,total);
    assert(all.valid&&all.level==100&&all.xp==0&&all.credited==total);
    assert(xp_for_defeat(1,1)==13&&xp_for_defeat(99,99)==307);
    assert(xp_for_defeat(11,1)==0&&xp_for_defeat(10,1)>0);
    assert(xp_for_defeat(25,25,0)==0&&xp_for_defeat(25,25,10001)==0);
    assert(2*xp_for_defeat(25,25,5000)<=xp_for_defeat(25,25));
    assert(xp_for_defeat(1,100)<=int((10+3*11)*1.25));
    assert(xp_for_defeat(100,100)==0&&xp_for_defeat(1,0)==0);
    assert(xp_for_harvest(10,10,3)==9&&xp_for_harvest(10,10,0)==0);
    assert(xp_for_harvest(50,1,100)==0&&xp_for_harvest(100,100,1)==0);
    std::cout<<"CLASS CATALOG: 20/20 stable abilities, 4 auto profiles, unlocks, exact engine fields, all XP boundary and level-share rules PASS\n";
    std::cout<<"L1->100 total XP "<<total<<"; first tiers";
    for(int l:{1,5,9,10,25,40,60,80,99})
        std::cout<<" L"<<l<<"="<<xp_to_next(l)<<"/"<<xp_for_defeat(l,l);
    std::cout<<" xp threshold/equal mob reward\n";
}
