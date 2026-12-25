#include "classes.hpp"
#include <algorithm>
#include <limits>

namespace mmo::combat {
namespace {
using T=TargetMode;
using E=EffectKind;
using I=ClassSkillId;
constexpr SkillId id(I v){return static_cast<SkillId>(v);}
constexpr AbilityDef make(I key,uint8_t job,int level,T target,int reach,
    uint16_t cast,uint16_t cd,int cost,int damage,int heal,E effect=E::none,
    uint16_t duration=0,int magnitude=0,bool move=false,
    E second=E::none,uint16_t second_ticks=0,int second_bp=0,
    int execute_below_bp=0,int execute_damage_bp=0) {
    // All five current class spells per class are single-target or self.
    // 0.1s native tick and 10000 basis points; costs are of max energy.
    // Q retains the existing class mobility in World, not a second ability.
    return AbilityDef{id(key),job,level,target,reach,0,1,cast,cd,8,
        cost,damage,heal,effect,duration,magnitude,move,cast>0,second,second_ticks,second_bp,
        execute_below_bp,execute_damage_bp};
}
constexpr ClassSkill catalog[]={
    {make(I::warrior_heavy,0,1,T::enemy,150,3,45,1200,17000,0),
        "Тяжёлый удар","Ближний урон. Удерживайте врага в радиусе удара."},
    {make(I::warrior_guard,0,1,T::self,0,0,120,1500,0,0,E::guard,30,3500,true),
        "Щит навстречу","Защита на 3 сек.; уменьшает входящий урон."},
    {make(I::warrior_challenge,0,5,T::enemy,400,2,100,1000,0,0,E::threat,25,20000),
        "Вызов","Повышает угрозу против моба. Не меняет цель в PvP."},
    {make(I::warrior_bash,0,10,T::enemy,150,2,120,1000,9000,0,E::interrupt,0,0,false,E::slow,20,2000),
        "Сбивающий толчок","Прерывает активное применение и кратко замедляет."},
    {make(I::warrior_cover,0,25,T::friendly,220,0,180,1400,0,0,E::guard,40,2000,true),
        "Прикрытие союзника","Защита союзника или себя: −20% входящего урона на 4 сек. Не суммируется с более сильной защитной стойкой."},

    {make(I::ranger_precise,1,1,T::enemy,520,5,45,1000,16000,0),
        "Точный выстрел","Сильный дальний физический выстрел."},
    {make(I::ranger_snare,1,1,T::enemy,460,4,100,1200,8000,0,E::slow,30,2500),
        "Сдерживающий выстрел","Урон и замедление на 3 сек."},
    {make(I::ranger_mark,1,5,T::enemy,600,2,140,1000,0,0,E::vulnerability,50,800),
        "Меткий след","Ослабляет цель для последующего урона; не суммируется."},
    {make(I::ranger_disrupt,1,10,T::enemy,460,3,120,1000,7000,0,E::interrupt),
        "Срыв прицела","Выстрел прерывает активное прерываемое применение."},
    {make(I::ranger_dodge,1,25,T::self,0,0,180,1400,0,0,E::guard_once,30,4000,true),
        "Уклонение","−40% урона от одного прямого попадания в следующие 3 сек.; не расходуется периодическим уроном."},

    {make(I::mage_fire,2,1,T::enemy,520,9,45,1200,18000,0),
        "Огневой сгусток","Дальний магический удар; для применения остановитесь."},
    {make(I::mage_ward,2,1,T::friendly,460,3,140,1500,0,0,E::shield,60,2000),
        "Оберег","Поглощает урон союзнику или себе до 6 сек."},
    {make(I::mage_heal,2,5,T::friendly,460,11,55,1800,0,16000),
        "Светлая нить","Лечит одного живого союзника или самого мага."},
    {make(I::mage_ice,2,10,T::enemy,500,7,180,1500,8000,0,E::root,15,0),
        "Ледяные оковы","Урон и краткая остановка движения, без запрета действий."},
    {make(I::mage_cleanse,2,25,T::friendly,460,5,220,1500,0,0,E::cleanse_one),
        "Развеять","Снимает один вредный эффект с союзника или себя; приоритет сильному контролю."},

    {make(I::greatsword_sweep,3,1,T::enemy,180,6,45,1400,17500,0),
        "Рассекающий удар","Мощный замах двуручным мечом; стойте на месте до попадания."},
    {make(I::greatsword_bleed,3,1,T::enemy,180,4,90,1200,8500,0,E::dot,40,2200),
        "Кровавая борозда","Оставляет кровотечение: периодический урон на 4 сек."},
    {make(I::greatsword_break,3,5,T::enemy,180,5,120,1200,7000,0,E::vulnerability,50,1200),
        "Слом защиты","Повышает входящий урон цели на 12% на 5 сек.; не суммируется."},
    {make(I::greatsword_execute,3,10,T::enemy,180,7,140,1800,12000,0,E::none,0,0,false,E::none,0,0,3500,23000),
        "Добивание","Медленный удар; если у цели при попадании не более 35% здоровья, наносит усиленный урон."},
    {make(I::greatsword_parry,3,25,T::enemy,180,2,160,1200,7500,0,E::interrupt),
        "Отбив клинком","Быстрый ответ двуручным мечом: прерывает применение противника."},
};
constexpr std::array<std::array<SkillId,class_skill_count>,4> skill_ids{{
    {{id(I::warrior_heavy),id(I::warrior_guard),id(I::warrior_challenge),id(I::warrior_bash),id(I::warrior_cover)}},
    {{id(I::ranger_precise),id(I::ranger_snare),id(I::ranger_mark),id(I::ranger_disrupt),id(I::ranger_dodge)}},
    {{id(I::mage_fire),id(I::mage_ward),id(I::mage_heal),id(I::mage_ice),id(I::mage_cleanse)}},
    {{id(I::greatsword_sweep),id(I::greatsword_bleed),id(I::greatsword_break),id(I::greatsword_execute),id(I::greatsword_parry)}}
}};
static_assert(sizeof(catalog)/sizeof(*catalog)==4*class_skill_count);
constexpr std::array<ClassAuto,4> basic_attacks{{{14,3,10000},{15,5,10000},{17,7,9000},{20,7,11000}}};
constexpr bool level_valid(int lvl){return lvl>=1&&lvl<=max_character_level;}

int level_reward_scale(int recipient,int victim) {
    const int diff=victim-recipient;
    if(diff<=-10)return 0;
    if(diff<-3)return (diff+10)*10000/7;
    // The target's own level already raises its base XP. Limit uphill bonus.
    return diff>3?std::min(12500,10000+(diff-3)*500):10000;
}
}

const std::array<SkillId,class_skill_count>* class_skill_ids(uint8_t job) noexcept {
    return job<skill_ids.size()?&skill_ids[job]:nullptr;
}
const ClassSkill* class_skill(SkillId key) noexcept {
    for(const auto& skill:catalog)if(skill.ability.id==key)return &skill;
    return nullptr;
}
const AbilityDef* class_ability(SkillId key) noexcept {
    const auto* skill=class_skill(key);
    return skill?&skill->ability:nullptr;
}
bool class_skill_unlocked(uint8_t job,int level,SkillId key) noexcept {
    const auto* ability=class_ability(key);
    return level_valid(level)&&ability&&ability->job==job&&level>=ability->level;
}
const ClassAuto* class_auto(uint8_t job) noexcept {
    return job<basic_attacks.size()?&basic_attacks[job]:nullptr;
}
int xp_to_next(int lvl) noexcept {
    if(!level_valid(lvl)||lvl==max_character_level)return 0;
    const int early=std::max(0,lvl-9),mid=std::max(0,lvl-39),late=std::max(0,lvl-69);
    return 60*lvl+4*early*early+2*mid*mid+3*late*late;
}
ExperienceProgress add_experience(int level,int xp,int64_t award) noexcept {
    if(!level_valid(level)||xp<0||award<0)return {level,xp,0,0,false};
    // Legacy profiles could contain in-level XP at level 100; it is now capped.
    if(level==max_character_level)return {level,0,0,0,true};
    if(xp>=xp_to_next(level))return {level,xp,0,0,false};
    int remaining=-xp;
    for(int l=level;l<max_character_level;++l)remaining+=xp_to_next(l);
    const int applied=int(std::min<int64_t>(award,remaining));
    const int original=level;
    xp+=applied;
    while(level<max_character_level&&xp>=xp_to_next(level)){
        xp-=xp_to_next(level);
        ++level;
    }
    if(level==max_character_level)xp=0;
    return {level,xp,applied,level-original,true};
}
int xp_for_defeat(int recipient,int creature,int share_bp) noexcept {
    if(!level_valid(recipient)||!level_valid(creature)||recipient==max_character_level||
       share_bp<=0||share_bp>10000)return 0;
    const int scale=level_reward_scale(recipient,creature);
    // Very high-level creatures cannot grant an outsized carry reward to low levels.
    const int reward_level=std::min(creature,recipient+10);
    const int64_t xp=int64_t(10+3*reward_level)*scale*share_bp/100000000;
    return int(xp);
}
int xp_for_harvest(int recipient,int resource,int units) noexcept {
    if(!level_valid(recipient)||!level_valid(resource)||recipient==max_character_level||units<=0)return 0;
    const int scale=level_reward_scale(recipient,resource);
    const int reward_level=std::min(resource,recipient+10);
    // Integer result, credited units only. Ledger must prove the same resource
    // stack was debited before granting; repeat collection/sale is not a new event.
    const int64_t xp=int64_t(2+reward_level/10)*units*scale/10000;
    return int(std::min<int64_t>(xp,std::numeric_limits<int>::max()));
}
}
