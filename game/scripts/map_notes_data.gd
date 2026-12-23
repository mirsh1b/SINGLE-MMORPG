extends RefCounted
## Cartographer's proposed names on the owner's existing painted atlas.
## These are planning annotations, not native spawned NPCs, raids, bosses or
## village economies. All levels are derived from the native growth-zone rule.
# The geographic sample is in macro tiles; text anchor is in atlas pixels.
const ZONE_LABELS:=[
	{"name":"Стартовые земли","macro":Vector2(50.5,91.5),"at":Vector2(352,394),"color":"#9bcc7b"},
	{"name":"Древние леса","macro":Vector2(83.5,115.5),"at":Vector2(490,535),"color":"#8ec9a1"},
	{"name":"","macro":Vector2(133.5,34.5),"at":Vector2(763,126),"color":"#c3dff1"},
	{"name":"","macro":Vector2(218.5,139.5),"at":Vector2(1330,647),"color":"#f3c477"},
	{"name":"","macro":Vector2(219.5,47.5),"at":Vector2(1468,246),"color":"#f19a70"},
	{"name":"Проклятые земли","macro":Vector2(213.5,94.5),"at":Vector2(1340,464),"color":"#c7a6df"},
]
# Position is at the engraved symbol center. Kind: village / dungeon / boss.
# fraction picks a proposed level inside the current authoritative zone's
# range. A missing/zero native range is never replaced with an invented one.
const POI:=[
	{"name":"Ольховая слобода","at":Vector2(352,429),"kind":"village","fraction":0.0},
	{"name":"Мельничный двор","at":Vector2(386,559),"kind":"village","fraction":0.0},
	{"name":"Сосновый хутор","at":Vector2(339,234),"kind":"village","fraction":0.0},
	{"name":"Камышовый причал","at":Vector2(593,706),"kind":"village","fraction":0.0},
	{"name":"Береговая застава","at":Vector2(872,588),"kind":"village","fraction":0.0},
	{"name":"Сухая балка","at":Vector2(1202,436),"kind":"village","fraction":0.0},
	{"name":"Солнечная стоянка","at":Vector2(1371,510),"kind":"village","fraction":0.0},
	{"name":"Янтарный караванный двор","at":Vector2(1475,633),"kind":"village","fraction":0.0},
	{"name":"Тихая долина","at":Vector2(1016,701),"kind":"village","fraction":0.0},
	{"name":"Древние корни","at":Vector2(518,598),"kind":"dungeon","fraction":0.62},
	{"name":"Затерянный грот","at":Vector2(230,186),"kind":"dungeon","fraction":0.70},
	{"name":"Ледяная расщелина","at":Vector2(944,205),"kind":"dungeon","fraction":0.60},
	{"name":"Заброшенные катакомбы","at":Vector2(1140,553),"kind":"dungeon","fraction":0.54,"proposed_level":34},
	{"name":"Грот восточного берега","at":Vector2(1411,403),"kind":"dungeon","fraction":0.72,"proposed_level":42},
	{"name":"Страж Белого хребта","at":Vector2(1062,119),"kind":"boss","fraction":0.90},
	{"name":"Хозяин Пепельных земель","at":Vector2(1522,285),"kind":"boss","fraction":0.90},
	{"name":"Страж Проклятых земель","at":Vector2(1324,444),"kind":"boss","fraction":0.90},
	{"name":"Песчаный колосс","at":Vector2(1599,580),"kind":"boss","fraction":0.92},
]
