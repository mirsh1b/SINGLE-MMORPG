# Журнал разработки

## M001 — основание проекта
- Согласованные правила владельца закреплены в AGENTS.md; начальная структура C++ ядра, Godot-представления и тестов описана в docs/architecture.md.
- Проверен исходный main adb2d455592e341097a8677b1d452fa68d299865; установлен официальный Godot 4.8 stable 6b1d9928d.
- Пока нет игрового запуска, симуляции или результата художественной приёмки. Следующий шаг: реальное независимое C++ ядро и тесты, затем соединение с Godot и игровые ассеты.

## M002 — авторитетный непрерывный мир
- Реальное C++17 ядро: 288×192 клетки, 5 биомов и берег/река, три мостика, 15 посещаемых поселений и ресурсных мест. Путь до каждого из стартовой точки проверен, пересечение препятствий проверяет общее ядро. Нормализованный ввод, маршрут к клику, собственная позиция/состояние/класс/уровень/инвентарь/план каждого NPC.
- 1 игрок и 8 автономных NPC. Все обрабатываются фиксированным тиком 100 мс, трёхклассовые характеристики, сбор/продажа/отдых/прогресс одинаковы независимо от источника команд. Пока нет полноценного боя, экипировок, партий или гильдий.
- `sh tools/test_core.sh`: 15/15 доступных мест, повторяемые состояния 8/8 NPC, все реально заработали опыт и уровни. У игрока проверены диагональ, переход через мост и одинаковый сбор. Отдельный headless dev benchmark: 1 игрок +1999 NPC ×300 тиков = 202,941 мс на этом Linux; 1999 совершили ресурсное действие. Это не FPS, не полноценная симуляция будущих боёв и не включение всех в игровую сцену.
- Владелец запросил всю карту и движение персонажа; следующие патчи соединят проверенную навигацию с визуальным бесшовным представлением, четырьмя направлениями и анимацией.

L001 — Go-контракт самостоятельного лаунчера, проверка GitHub Release manifest и SHA-256, обработка отсутствующих/битых/обрезанных пакетов; тесты Go прошли. UI и применение обновлений следующим микропатчем.

L002 — установка игры в отдельный неизменяемый каталог; безопасная распаковка/полный SHA-256 инвентарь, ремонт без удаления старых файлов, офлайн запуск и отдельный helper self-update с rollback и проверкой старта. Локальные тесты Go зелёные; фактическое исполнение на Windows ещё не проверено.

## M003 — первый настоящий игровой срез
- После закрепления официального godot-cpp 10.0.1-stable (7d69bf214ce5f4bd2a75ce9047f606bdd536e679, API 4.8, урезанный SDK профиль RefCounted/OS) Linux GDExtension реально собран, штатный проект Godot 4.8 импортирован и запущен. Игровые правила идут через native WorldBridge, визуализация отдельных чанков C++ данные не меняет.
- Собственные три пиксельных атласа, 36 направленных кадров героев, выбор 3 классов, WASD/ЛКМ, idle/ходьба, HUD, ники/уровни/HP, миникарта и M с маршрутом, 25 максимум соседних визуальных чанков. Реальные текущие данные мира, не условная иллюстрация.
- Фактический запуск на Godot 4.8 × Mesa OpenGL 4.5 llvmpipe/приватный Xvfb 1280×720. Через главную сцену проверены выбор героя, M/маршрут через мост, исчезновение старых визуальных чанков и продолжение жизни всех 8 жителей: 9 actors, 15 мест, ticks 370, autonomous action actors 8. Три фактических PNG сохранены владельцу отдельно. Внешний визуал пока упрощён относительно референсов; требуется масштаб и богатство окружения.
- Переименование владельцем: mirsh1b/mmorpg-offline → mirsh1b/SINGLE-MMORPG, origin обновлён на тот же repository ID. Игра называется SINGLE MMORPG. Не создано ни экспортной сборки, ни Release.

L003 — реальный SINGLE MMORPG launcher с локальным защищённым app-mode UI, самостоятельным pixel-art, состоянием версий/прогресса, настройками, офлайн запуском и обновлениями; канонический подтверждённый repo. Go-тесты зелёные и обе платформы компилируются, Windows runtime ещё не заявлен.

M004 — приняты воспроизводимые исходники восьми построек с размеченными основаниями, 11 растений, 56 вариантов поверхности и 12 картографических символов. Атласы импортированы Godot 4.8, базовые C++ и игровой smoke прошли. Этот патч ещё не меняет размещение в мире.
L004 — полный реальный локальный Linux self-update двух версий через отдельный helper, блокировка старого процесса, startup receipt PID/версия и сохранённый backup; доступный release→install→verify→offline запуск тестового процесса; прерванные загрузки не оставляют staging. Все тесты Go зелёные; без реального Windows запуска и игрового релиза.

M005 — 2304×1536 физических клеток в единой симуляции, 7 больших городских районов с коллизией настоящих зданий. Иерархический поиск проверяет проходимость каждого перехода. Липовец → Рубеж: 608 клеток, 2:40 воином. Из 15 мест все достижимы, 8/8 жителей развивались независимо. Вход Godot, класс, переход через мост и реальная отрисовка квартала проверены; художественная приёмка не объявлена.

M006 — полноэкранный атлас M на основе макета, проекция туда и обратно, реальные игрок/счётчик/пеший маршрут. Мир/регион, зум/панорама и клавиатура. Масштаб ×8, 6305 round-trip, реальная кнопка маршрута и переход через мост проверены через игровой вход. Геометрия макроберега пока не 1:1, отдельная задача.

M007 — оригинальные спрайты трёх классов, 36 направленных кадров с шагами, компактный HUD и лента реальных действий NPC. Q — манёвр класса, E — взаимодействие, M — карта: кликабельные слоты и клавиши. C++ проверяет общие энергию, скорость и откат приёма для NPC и героя. Native тесты и основной игровой вход с отрисовкой прошли.

M008 — физический материк и вулканический остров по предоставленному атласу; 36 254 сухих макроклетки, 18 382 морских, 592 речных и 68 настилов. Проходимость острова отдельно проверена со снятым настилом (пути нет) и с обычным героем по настилу (378 секунд). На рынке 9 типов объектов с коллизией по основаниям, исходный грунт сохранён. Локальная миникарта показывает реальные дороги, героя и жителей. Основной игровой вход и C++ тесты прошли.

M009 — обновлены восемь масштабированных построек без изменения коллизий; подписи героев вынесены поверх перекрытий и разделяются при тесном проходе, стартовые позиции разнесены. На M реальные настилы выбираются по надписи и расстояние считается от маршрута. Тесты C++ моря/острова, основная сцена, 6305 round-trip и настоящий клик-переход Липовец → Рубеж за 1600 тиков прошли. В клиент передан реальный кадр Липовца (не финальная художественная приёмка).

M010 — компактный офлайн-чат с вводом и историей. Команды /кто, /где и /цель читают реальные координаты и намерения C++; обращение по имени работает только в радиусе слышимости. В режиме ввода клавиши не расходуют энергию героя. Проверка Enter, фокуса, ответов, обычного сообщения, кнопки приёма и штатного запуска прошла.

M011 — исправлено визуальное чтение Волчьего моста: 24×16 физических клеток настила, по обе стороны вода, опоры и гербы, две настоящие заставы с непроходимыми основаниями, мягкое отдаление на подходе и ручной зум колесом. При обычном движении за пределами камеры жители продолжили путь. Обновлены 11 используемых силуэтов растительности. Сверены независимые маски коллизий (в том числе 384 клетки настила), 15 маршрутов, остров, кадры рынка и моста в OpenGL. Это не симуляция уже готового боя 30×30.

M012 — зафиксирован контракт семи функциональных городских типов и проверяемые требования к бесшовным входам, непроходимым стенам, скрытию крыши и общей навигации NPC. Это микропатч документации: действующие города не переставлялись, семь готовых помещений и экономические услуги не заявлены. Отдельно в работе один прототип трактира.

M013 — общий C++ контракт регионального наполнения защищает воду, мосты, дороги, проходы между секторами и центры городов. Зафиксированы диапазоны зон, независимая спорная территория, хардкорный прогресс, три масштаба наблюдения и семь систем будущего живого мира. Проклятая зона ограничена красной стороной восточной пустоши, не отнимает клетки Песков. 8901 защищённая клетка, контрольные биомы, пути и игровой запуск проверены. Механики рынка, PvP и владений не включены.

M014: Eastern and southern regional dressing: 4,187 deterministic native props, 12 original species of scenery, 9 walked routes; two real Godot viewport checks at the Oasis and Ash outpost. Enemies and combat are separate.

M015: West/north authored scenery (3122, 12 original atlas entries); 3665 footprint cells and 15/15 connected sites verified. Owner acceptance criteria for large enterable premises: 420+ fine tiles, 30 reachable spots, matching new exterior art.

M016: 24 deterministic native camps of 8 original species, 57 distinct inhabitants separate from the 9 playerlike actors. All 57 walked independently at 2,000 offscreen ticks; per-species walkable home/leash/level/IDs verified. Three actual Godot screenshots after native travel (forest, polar and volcanic), genuine three-wolf render + movement test. Fixed previous regression oracle: ground cover is traversable; regional solids/house footprints remain blocked. Combat/loot/respawn not shipped.

L005 — обновлён интерфейс лаунчера: оригинальный концепт порта, новое оформление главного окна и настроек, сводка доступного релиза. Код установки и самообновления без изменений. Настоящий запуск Go/Chromium: проверка GitHub, нет стабильного релиза, заблокирован запуск, настройки/повторная проверка/выход исправны; окно 1040×750 и проверка ширины 375 px. go test -count=1 ./... и go vet ./... прошли. Сборка не публиковалась.

M017: Z or the minimap View button toggles near character art and a tactical camera with three class emblems / real HP, separate creatures and level markers. M opens the atlas. Native tick/identity continuity verified with headless and real Godot graphics. No fabricated party or ownership.

M018: enemy nameplates and tactical badges use the current monster minus player level (six readable tiers); 13 boundary cases, same live entity recomputed after level change, genuine wolf and basalt gameplay frames verified. No combat balance or targeting effects.

M019: seamless woodland and northern snow surfaces; old solid conifers and boulders now use northern art where applicable. Native terrain/collision unchanged; renewed 2 engine captures by actual route through the wolf camp and Northern Ridge.

M020: 24×18 Lipovets inn, 11 pieces with real collision, two-cell doorway, 30 distinct accessible seats, 30 simultaneous routed visitors reached seats. Normal world had 6 real autonomous visits into/out. Always-open occupied room visible from street, entrance sign, one title on entry, region restored on exit; graphical test PASS. Original separate exterior art retained but never covers the interior. No unfinished economic services claimed.
S001: authoritative C++ services ledger for real Actor wallets and finite vendor inventory; paid consumables, per-actor bank deposit/withdraw with overflow/stock/funds/role/range guards; strict sequenced replay receipts; 30 individually reserved physical seats (0.5 tile), tick-based recovery, movement/closure release; versioned transactional checkpoints for wallet, inventory, bank, stock, receipts and valid seat state. Legacy empty state leaves initialized world unchanged, unknown/damaged data rejected. Independent native test passed with -Werror at 86c1fa8; actual World/UI integration and staff placements pending U/M3/M2; no build or release.

M021: world / region / politics views share the same atlas and authoritative zone lookup. Six native progression ranges, 464 disputed cells with neutral ownership; 18 design-only regional labels distinguished from working services. Native point-to-point travel preserved.

M022: all seven Lipovets civic interiors now occupy distinct physical plots: 7/7 entered and exited on foot, 224 distinct reachable places, detailed original open floor and furnishings per building. Chunked visuals, entrance plaques and one-shot room title preserved. A real city-street fallback connects obstructed coarse sector centres without snapping/teleporting. Bank/arena/fortress actual native-engine frames. Physical rooms are not seven finished service systems.

C001/Q001: five deterministic character slots and private bank/food/command receipt per profile; inactive characters are never NPCs. UTF-8 names, level/class stats, transactional malformed/unknown schema handling; programmatic create/select/reopen and independent actor wallets verified. Front menu wired in a subsequent patch.

M023: integrated the local world gate, five persistent named heroes, physically staffed tavern (08–23) and bank (09–18), actual stock, deposits and withdrawals, 30 shared rest seats. Native/Godot integration: five independent profiles, unchanged 9 people / 57 creatures, offscreen state, two fresh Godot processes retaining purchases (6 gold / 2 food) and local time. Authenticated graphical route from the new gate to Rubezh via player input still takes 160 simulated seconds. Damaged save rejected; no release or Windows game build.
L006 — Win64 launcher v0.1.1 uses portable default <EXE parent>/SINGLE-MMORPG, immutable games/ versions, sibling data/ and same-dir self-update/rollback. Explicit --data remains QA override. Verified legacy active game copied only from manifest without deleting old data or overriding existing pointer; blocked/unwritable paths fail clearly, no silent AppData fallback. Actual child receives -- --save-root <absolute portable/data> (game-side support verified across two independent Godot processes in M023). 12 Go tests, vet, real moved Linux process with spaces/Unicode + distinct CWD, legacy copy, actual launch arg and old/helper/new self-update passed; Windows EXE and Windows test binary cross-compiled. No Windows native runtime or genuine game Release verified, no release published.

D001: clarified the owner's seven facility contracts, separating currently working gold/food/rest and physical interiors from planned inventory, market, matched arena, mounts and guild governance. No gameplay or release change.

M024: 100 independently simulated residents plus one selected hero (57 separate creatures). Reopened a genuine pre-upgrade eight-NPC two-process save with unchanged 6 gold / 2 food; all 8 NPC/57 creature records and time retained, 92 new residents start at level one. Unique names, classes, seeded nonoverlapping positions across 15 sites, 89 distant new residents performed actual actions; post-migration replay, roster, service balance, local chat and graphical 160s route passed. Phase 2 scope and Gate B recorded, not claimed complete.

M025: authoritative grid line-of-sight primitive for the shared target resolver: 14 actual door approaches passed in both directions and 138 solid wall sections blocked from both sides. Fresh Godot world independently checked 100/100 level-one, zero-XP, distinct named residents including both workers. Previous saves retain actual progression. This is not a finished battle system.

M026: shared native catalogue for three different basic attacks and twelve stable class abilities, with native 1/1/5/10 unlocks and one XP curve from 1 to 100. HUD, roster and world checkpoints now use the same threshold. Real collected units, not an imaginary cavern fight, give gathering XP; reaching a level adds only the new stat capacity. Catalogue/XP boundaries, core routes and roster restoration passed. Abilities are not yet exposed as working fights until the common resolver is connected.

M027: versioned personality derived from the permanent seed and identity; all 100 combinations unique in baseline. Risk/energy thresholds, desired sale quantity, preference for resource locations and tavern visits with genuinely nearby people change NPC decisions. Actual /характер Имя reports those same traits. Native personality test, actual chat, physical smoke/98 independent actors and migration-compatible schema PASS. Not a claim that guild politics or social memory already exist.
