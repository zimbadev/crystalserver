-- Cyclopedia area index, shared by area music and city ambience.
--
-- Source of the geometry: the Discovery System (data/scripts/discovery_geometry.lua = the client's
-- own subarea masks, plus the floor overrides in discovery_system.lua), the same footprints behind
-- "You have entered/left <subarea>". discovery_system.lua hands its finished subarea list to
-- WorldAreas.register(), which pushes it into the C++ index (src/game/zones/world_areas.hpp) with
-- the city flags and city boxes below, then builds it. Lookups: Game.getWorldArea(pos) in Lua,
-- g_worldAreas().find()/isCity() in C++.
--
-- Music ids are MusicTemplate ids of the client sounds .dat (the u16 a 0x85 type-1 packet carries).
-- They were decoded from the 15.30 client's sounds .dat and matched byte-for-byte against the
-- official soundtrack release (719 Ab'Dendriel ... 774 Marapur).

WorldAreas = WorldAreas or {}

-- MusicTemplate id -> official track name (sound id in the .dat in brackets)
WorldAreas.TRACKS = {
	[7] = "Tibia Anthem (title, sound 1)",
	[8] = "Tiquanda (561)",
	[10] = "Ab'Dendriel (719)",
	[11] = "Carlin (720)",
	[12] = "Darama (721)",
	[13] = "Edron (722)",
	[14] = "Zao / Secluded Island (723)",
	[15] = "Feyrist (724)",
	[16] = "Quirefang and More (725)",
	[17] = "Kazordoon (726)",
	[18] = "Oramond / Rathleton (727)",
	[19] = "Hrodmir / Svargrond (728)",
	[20] = "Thais (729)",
	[21] = "Thais City (730)",
	[22] = "King Tibianus / Queen Eloise / Emperor Kruzak (731, immediate)",
	[23] = "Venore (732)",
	[24] = "Yalahar (733)",
	[25] = "Special Boss Lairs (734, immediate)",
	[26] = "Kilmaresh (735)",
	[27] = "Dawnport / Rookgaard (736)",
	[29] = "Marapur (774)",
	[30] = "Podzilla's Biosphere (828)",
	-- 31 (873), 33 (906), 34 (907), 35 (942): newer tracks (after Podzilla's Biosphere, 828), not in
	-- the official soundtrack release (21 tracks + anthem). Left unused rather than guessed; map them
	-- once their area is known.
}

-- Immediate tracks (EMusicType MUSIC_IMMEDIATE in the .dat): no arrival delay, no battle gate.
WorldAreas.IMMEDIATE = { [22] = true, [25] = true }

-- Cyclopedia main area -> track. "Quirefang and More" covers Quirefang, Krailos, Vandura and
-- Roshamuul (13.00 shipped "background music for all 20 Areas", and these four are the only main
-- areas without a soundtrack title of their own).
WorldAreas.MUSIC_BY_MAIN = {
	[1] = 10, -- Ab'Dendriel
	[2] = 12, -- Southern Darama
	[3] = 11, -- Carlin
	[4] = 12, -- Northern Darama
	[5] = 27, -- Dawnport
	[7] = 13, -- Edron
	[8] = 14, -- Zao
	[9] = 15, -- Feyrist
	[11] = 16, -- Quirefang
	[14] = 17, -- Kazordoon
	[16] = 16, -- Krailos (Quirefang and More)
	[17] = 16, -- Vandura (Quirefang and More)
	[19] = 8, -- Tiquanda
	[20] = 18, -- Oramond
	[22] = 16, -- Roshamuul (Quirefang and More)
	[23] = 19, -- Hrodmir
	[24] = 20, -- Thais
	[25] = 23, -- Venore
	[27] = 24, -- Yalahar
	[305] = 25, -- Boss Lairs
	[352] = 14, -- Secluded Island
	[355] = 26, -- Kilmaresh
	[434] = 29, -- Marapur
}

-- Subarea -> track, over the main area's.
WorldAreas.MUSIC_BY_SUB = {
	[28] = 21, -- Thais City
	[317] = 27, -- Rookgaard (its Cyclopedia main area is Thais)
	[494] = 30, -- Podzilla Stalk
	[496] = 30, -- Podzilla Maw
}

-- Hand-made music boxes, checked before the area: the three throne rooms of the "King Tibianus,
-- Queen Eloise and Emperor Kruzak" track (NPC spawns in world-npc.xml +- the hall).
WorldAreas.MUSIC_BOXES = {
	{ name = "throne-thais", track = 22, from = { x = 32302, y = 32163 }, to = { x = 32320, y = 32181 }, floors = { 6 } },
	{ name = "throne-carlin", track = 22, from = { x = 32305, y = 31745 }, to = { x = 32323, y = 31763 }, floors = { 7 } },
	{ name = "throne-kazordoon", track = 22, from = { x = 32617, y = 31915 }, to = { x = 32635, y = 31931 }, floors = { 3 } },
}

-- City subareas: every town's own subarea. Subarea id -> town. Game.getWorldArea(pos).city is
-- true inside them and inside the city boxes below.
WorldAreas.CITIES = {
	[28] = "Thais",
	[271] = "Carlin",
	[272] = "Kazordoon",
	[273] = "Ab'Dendriel",
	[275] = "Edron",
	[276] = "Venore",
	[296] = "Darashia",
	[297] = "Ankrahmun",
	[298] = "Svargrond",
	[299] = "Yalahar",
	[300] = "Farmine", -- approximate (underground) area
	[301] = "Rathleton",
	[302] = "Gray Beach",
	[308] = "Feyrist",
	[309] = "Port Hope",
	[312] = "Liberty Bay",
	[315] = "Dawnport",
	[357] = "Issavi",
	[391] = "Bounac",
	[498] = "Candia",
}

-- City boxes: town parts the client masks do not cover (masks are surface footprints, floors 0-7),
-- i.e. temples and depots underground, and towns whose subarea is mostly wilderness. Each box is
-- attached to a subarea (music + "which area") and counts as city; a city box also wins over a
-- non-city footprint (Kazordoon's halls above z7 lie on "Kazordoon Surroundings" pixels).
-- Checked against every town temple at startup ([WORLD_AREA] coverage line). The first rows are
-- hand-made, the generated block below was produced from the map.
WorldAreas.CITY_BOXES = {
	{ sub = 272, town = "Kazordoon", from = { x = 32585, y = 31880 }, to = { x = 32690, y = 31962 }, floors = { 8, 9, 10, 11, 12 } }, -- west to the Iron Guildhall / Tunnel Gardens / shops
	{ sub = 272, town = "Kazordoon", from = { x = 32575, y = 31900 }, to = { x = 32640, y = 31962 }, floors = { 2, 3, 4 } }, -- Nobility Quarter, upper halls (only dwarf city guards spawn here)
	{ sub = 275, town = "Edron", from = { x = 33198, y = 31798 }, to = { x = 33236, y = 31830 }, floors = { 8 } },
	{ sub = 275, town = "Edron", from = { x = 33150, y = 31790 }, to = { x = 33185, y = 31825 }, floors = { 8, 9, 10 } },
	{ sub = 297, town = "Ankrahmun", from = { x = 33184, y = 32842 }, to = { x = 33206, y = 32864 }, floors = { 8 } },
	{ sub = 303, town = "Krailos", from = { x = 33640, y = 31648 }, to = { x = 33682, y = 31686 }, floors = { 6, 7, 8 } },
	{ sub = 200, town = "Roshamuul", from = { x = 33495, y = 32345 }, to = { x = 33575, y = 32395 }, floors = { 5, 6, 7 } },
	-- Whole underground town levels the generated rooms leave gappy; every one is free of hostile
	-- spawns.
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32625, y = 31640 }, to = { x = 32700, y = 31690 }, floors = { 8 } }, -- the shops under the trees
	{ sub = 275, town = "Edron", from = { x = 33248, y = 31828 }, to = { x = 33264, y = 31848 }, floors = { 3, 4, 5, 6 } }, -- magic shop tower
	{ sub = 276, town = "Venore", from = { x = 32900, y = 32060 }, to = { x = 32950, y = 32090 }, floors = { 6, 8, 9, 10, 11 } }, -- Arnold, the halls under the depot
	{ sub = 298, town = "Svargrond", from = { x = 32200, y = 31050 }, to = { x = 32275, y = 31110 }, floors = { 4, 6 } }, -- the town on the hill (z5 has winter wolves: not boxed)
	-- Generated from the map: every PZ/house room inside a town's envelope on any floor that is not
	-- city yet (basement flats, harbour flats, upper floors, depots under the town) + the room around
	-- each shop/bank NPC there (no hostile spawn inside).
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32707, y = 31643 }, to = { x = 32721, y = 31656 }, floors = { 5 } }, -- house 105
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32709, y = 31656 }, to = { x = 32719, y = 31666 }, floors = { 6 } }, -- house 45
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32723, y = 31663 }, to = { x = 32727, y = 31669 }, floors = { 6 } }, -- pz 3
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32716, y = 31625 }, to = { x = 32742, y = 31643 }, floors = { 7 } }, -- pz 223
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32729, y = 31657 }, to = { x = 32739, y = 31679 }, floors = { 7 } }, -- pz 111
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32670, y = 31608 }, to = { x = 32676, y = 31612 }, floors = { 8 } }, -- pz 3
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32707, y = 31650 }, to = { x = 32725, y = 31662 }, floors = { 8 } }, -- house 135
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32647, y = 31660 }, to = { x = 32655, y = 31680 }, floors = { 9 } }, -- house 85
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32655, y = 31660 }, to = { x = 32663, y = 31680 }, floors = { 9 } }, -- house 85
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32647, y = 31660 }, to = { x = 32655, y = 31680 }, floors = { 10 } }, -- house 85
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32655, y = 31660 }, to = { x = 32663, y = 31680 }, floors = { 10 } }, -- house 85
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32702, y = 31602 }, to = { x = 32706, y = 31608 }, floors = { 14 } }, -- pz 3
	{ sub = 273, town = "Ab'Dendriel", from = { x = 32737, y = 31599 }, to = { x = 32759, y = 31617 }, floors = { 15 } }, -- pz 284
	{ sub = 297, town = "Ankrahmun", from = { x = 33204, y = 32806 }, to = { x = 33213, y = 32815 }, floors = { 4 } }, -- pz 36
	{ sub = 297, town = "Ankrahmun", from = { x = 33202, y = 32804 }, to = { x = 33215, y = 32817 }, floors = { 5 } }, -- pz 96
	{ sub = 297, town = "Ankrahmun", from = { x = 33200, y = 32802 }, to = { x = 33217, y = 32819 }, floors = { 6 } }, -- house 191
	{ sub = 297, town = "Ankrahmun", from = { x = 33200, y = 32802 }, to = { x = 33217, y = 32819 }, floors = { 7 } }, -- house 190
	{ sub = 297, town = "Ankrahmun", from = { x = 33155, y = 32830 }, to = { x = 33159, y = 32834 }, floors = { 10 } }, -- pz 1
	{ sub = 297, town = "Ankrahmun", from = { x = 33232, y = 32801 }, to = { x = 33237, y = 32805 }, floors = { 12 } }, -- pz 2
	{ sub = 297, town = "Ankrahmun", from = { x = 33236, y = 32801 }, to = { x = 33240, y = 32805 }, floors = { 12 } }, -- pz 1
	{ sub = 297, town = "Ankrahmun", from = { x = 33107, y = 32801 }, to = { x = 33111, y = 32805 }, floors = { 13 } }, -- pz 1
	{ sub = 271, town = "Carlin", from = { x = 32336, y = 31846 }, to = { x = 32345, y = 31857 }, floors = { 4 } }, -- house 48
	{ sub = 271, town = "Carlin", from = { x = 32309, y = 31834 }, to = { x = 32324, y = 31849 }, floors = { 5 } }, -- house 144
	{ sub = 271, town = "Carlin", from = { x = 32336, y = 31846 }, to = { x = 32346, y = 31857 }, floors = { 5 } }, -- house 55
	{ sub = 271, town = "Carlin", from = { x = 32374, y = 31828 }, to = { x = 32392, y = 31837 }, floors = { 5 } }, -- house 80
	{ sub = 271, town = "Carlin", from = { x = 32384, y = 31839 }, to = { x = 32392, y = 31847 }, floors = { 5 } }, -- house 25
	{ sub = 271, town = "Carlin", from = { x = 32390, y = 31817 }, to = { x = 32396, y = 31826 }, floors = { 5 } }, -- pz 18
	{ sub = 271, town = "Carlin", from = { x = 32403, y = 31761 }, to = { x = 32412, y = 31773 }, floors = { 5 } }, -- house 54
	{ sub = 271, town = "Carlin", from = { x = 32293, y = 31817 }, to = { x = 32310, y = 31830 }, floors = { 6 } }, -- house 128
	{ sub = 271, town = "Carlin", from = { x = 32309, y = 31834 }, to = { x = 32323, y = 31849 }, floors = { 6 } }, -- house 130
	{ sub = 271, town = "Carlin", from = { x = 32336, y = 31846 }, to = { x = 32349, y = 31858 }, floors = { 6 } }, -- house 81
	{ sub = 271, town = "Carlin", from = { x = 32372, y = 31839 }, to = { x = 32392, y = 31847 }, floors = { 6 } }, -- house 85
	{ sub = 271, town = "Carlin", from = { x = 32374, y = 31828 }, to = { x = 32392, y = 31837 }, floors = { 6 } }, -- house 90
	{ sub = 271, town = "Carlin", from = { x = 32380, y = 31817 }, to = { x = 32395, y = 31826 }, floors = { 6 } }, -- pz 68
	{ sub = 271, town = "Carlin", from = { x = 32398, y = 31794 }, to = { x = 32409, y = 31807 }, floors = { 6 } }, -- house 80
	{ sub = 271, town = "Carlin", from = { x = 32401, y = 31761 }, to = { x = 32413, y = 31773 }, floors = { 6 } }, -- house 81
	{ sub = 271, town = "Carlin", from = { x = 32291, y = 31817 }, to = { x = 32310, y = 31832 }, floors = { 7 } }, -- house 164
	{ sub = 271, town = "Carlin", from = { x = 32302, y = 31834 }, to = { x = 32323, y = 31850 }, floors = { 7 } }, -- house 181
	{ sub = 271, town = "Carlin", from = { x = 32309, y = 31744 }, to = { x = 32334, y = 31761 }, floors = { 7 } }, -- pz 276
	{ sub = 271, town = "Carlin", from = { x = 32336, y = 31846 }, to = { x = 32349, y = 31857 }, floors = { 7 } }, -- house 80
	{ sub = 271, town = "Carlin", from = { x = 32401, y = 31757 }, to = { x = 32413, y = 31773 }, floors = { 7 } }, -- house 117
	{ sub = 271, town = "Carlin", from = { x = 32289, y = 31817 }, to = { x = 32302, y = 31829 }, floors = { 8 } }, -- house 90
	{ sub = 271, town = "Carlin", from = { x = 32307, y = 31836 }, to = { x = 32315, y = 31842 }, floors = { 8 } }, -- npc:Dane 54
	{ sub = 271, town = "Carlin", from = { x = 32315, y = 31756 }, to = { x = 32319, y = 31760 }, floors = { 8 } }, -- pz 1
	{ sub = 271, town = "Carlin", from = { x = 32317, y = 31797 }, to = { x = 32320, y = 31797 }, floors = { 8 } }, -- npc:Karl 4
	{ sub = 271, town = "Carlin", from = { x = 32322, y = 31772 }, to = { x = 32346, y = 31787 }, floors = { 8 } }, -- pz 210
	{ sub = 271, town = "Carlin", from = { x = 32331, y = 31841 }, to = { x = 32349, y = 31857 }, floors = { 8 } }, -- house 194
	{ sub = 271, town = "Carlin", from = { x = 32355, y = 31773 }, to = { x = 32364, y = 31786 }, floors = { 8 } }, -- pz 56
	{ sub = 271, town = "Carlin", from = { x = 32365, y = 31779 }, to = { x = 32369, y = 31783 }, floors = { 8 } }, -- pz 1
	{ sub = 271, town = "Carlin", from = { x = 32367, y = 31779 }, to = { x = 32371, y = 31783 }, floors = { 8 } }, -- pz 1
	{ sub = 271, town = "Carlin", from = { x = 32401, y = 31757 }, to = { x = 32414, y = 31786 }, floors = { 8 } }, -- house 151
	{ sub = 271, town = "Carlin", from = { x = 32352, y = 31773 }, to = { x = 32367, y = 31786 }, floors = { 9 } }, -- pz 111
	{ sub = 271, town = "Carlin", from = { x = 32387, y = 31766 }, to = { x = 32392, y = 31771 }, floors = { 9 } }, -- pz 4
	{ sub = 296, town = "Darashia", from = { x = 33212, y = 32461 }, to = { x = 33229, y = 32478 }, floors = { 6 } }, -- house 180
	{ sub = 296, town = "Darashia", from = { x = 33212, y = 32461 }, to = { x = 33229, y = 32478 }, floors = { 7 } }, -- house 196
	{ sub = 296, town = "Darashia", from = { x = 33216, y = 32386 }, to = { x = 33244, y = 32415 }, floors = { 7 } }, -- pz 605
	{ sub = 296, town = "Darashia", from = { x = 33177, y = 32372 }, to = { x = 33198, y = 32393 }, floors = { 8 } }, -- pz 199
	{ sub = 296, town = "Darashia", from = { x = 33187, y = 32378 }, to = { x = 33192, y = 32382 }, floors = { 8 } }, -- pz 2
	{ sub = 296, town = "Darashia", from = { x = 33188, y = 32376 }, to = { x = 33192, y = 32380 }, floors = { 8 } }, -- pz 1
	{ sub = 296, town = "Darashia", from = { x = 33190, y = 32378 }, to = { x = 33195, y = 32384 }, floors = { 8 } }, -- pz 4
	{ sub = 296, town = "Darashia", from = { x = 33190, y = 32386 }, to = { x = 33194, y = 32390 }, floors = { 8 } }, -- pz 1
	{ sub = 296, town = "Darashia", from = { x = 33191, y = 32387 }, to = { x = 33195, y = 32391 }, floors = { 8 } }, -- pz 1
	{ sub = 296, town = "Darashia", from = { x = 33203, y = 32452 }, to = { x = 33225, y = 32469 }, floors = { 8 } }, -- pz 260
	{ sub = 296, town = "Darashia", from = { x = 33227, y = 32381 }, to = { x = 33242, y = 32394 }, floors = { 8 } }, -- pz 59
	{ sub = 296, town = "Darashia", from = { x = 33231, y = 32466 }, to = { x = 33244, y = 32477 }, floors = { 8 } }, -- house 80
	{ sub = 296, town = "Darashia", from = { x = 33241, y = 32437 }, to = { x = 33262, y = 32457 }, floors = { 8 } }, -- house 306
	{ sub = 296, town = "Darashia", from = { x = 33257, y = 32446 }, to = { x = 33263, y = 32450 }, floors = { 12 } }, -- pz 3
	{ sub = 296, town = "Darashia", from = { x = 33258, y = 32442 }, to = { x = 33263, y = 32446 }, floors = { 12 } }, -- pz 2
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 3 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33276, y = 31830 }, to = { x = 33288, y = 31840 }, floors = { 3 } }, -- house 55
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 4 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33276, y = 31830 }, to = { x = 33288, y = 31840 }, floors = { 4 } }, -- house 55
	{ sub = 275, town = "Edron", from = { x = 33162, y = 31785 }, to = { x = 33178, y = 31821 }, floors = { 5 } }, -- house 298
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 5 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33276, y = 31830 }, to = { x = 33288, y = 31840 }, floors = { 5 } }, -- house 55
	{ sub = 275, town = "Edron", from = { x = 33162, y = 31785 }, to = { x = 33175, y = 31801 }, floors = { 6 } }, -- house 95
	{ sub = 275, town = "Edron", from = { x = 33193, y = 31847 }, to = { x = 33218, y = 31865 }, floors = { 6 } }, -- house 330
	{ sub = 275, town = "Edron", from = { x = 33269, y = 31795 }, to = { x = 33274, y = 31799 }, floors = { 6 } }, -- pz 2
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 6 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33271, y = 31798 }, to = { x = 33277, y = 31802 }, floors = { 6 } }, -- npc:Telas 20
	{ sub = 275, town = "Edron", from = { x = 33273, y = 31795 }, to = { x = 33279, y = 31799 }, floors = { 6 } }, -- pz 3
	{ sub = 275, town = "Edron", from = { x = 33193, y = 31847 }, to = { x = 33218, y = 31865 }, floors = { 7 } }, -- house 330
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 7 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33276, y = 31830 }, to = { x = 33288, y = 31840 }, floors = { 7 } }, -- house 55
	{ sub = 275, town = "Edron", from = { x = 33177, y = 31840 }, to = { x = 33193, y = 31852 }, floors = { 8 } }, -- house 117
	{ sub = 275, town = "Edron", from = { x = 33193, y = 31847 }, to = { x = 33218, y = 31865 }, floors = { 8 } }, -- house 330
	{ sub = 275, town = "Edron", from = { x = 33200, y = 31782 }, to = { x = 33208, y = 31791 }, floors = { 8 } }, -- house 30
	{ sub = 275, town = "Edron", from = { x = 33200, y = 31790 }, to = { x = 33224, y = 31799 }, floors = { 8 } }, -- house 126
	{ sub = 275, town = "Edron", from = { x = 33208, y = 31782 }, to = { x = 33224, y = 31791 }, floors = { 8 } }, -- house 78
	{ sub = 275, town = "Edron", from = { x = 33208, y = 31865 }, to = { x = 33221, y = 31879 }, floors = { 8 } }, -- house 110
	{ sub = 275, town = "Edron", from = { x = 33230, y = 31842 }, to = { x = 33241, y = 31860 }, floors = { 8 } }, -- house 120
	{ sub = 275, town = "Edron", from = { x = 33253, y = 31834 }, to = { x = 33262, y = 31846 }, floors = { 8 } }, -- house 48
	{ sub = 275, town = "Edron", from = { x = 33266, y = 31828 }, to = { x = 33270, y = 31832 }, floors = { 8 } }, -- pz 1
	{ sub = 275, town = "Edron", from = { x = 33270, y = 31818 }, to = { x = 33282, y = 31830 }, floors = { 8 } }, -- house 69
	{ sub = 275, town = "Edron", from = { x = 33276, y = 31829 }, to = { x = 33288, y = 31840 }, floors = { 8 } }, -- house 58
	{ sub = 275, town = "Edron", from = { x = 33256, y = 31826 }, to = { x = 33282, y = 31845 }, floors = { 9 } }, -- pz 368
	{ sub = 275, town = "Edron", from = { x = 33148, y = 31828 }, to = { x = 33159, y = 31837 }, floors = { 10 } }, -- pz 35
	{ sub = 275, town = "Edron", from = { x = 33258, y = 31824 }, to = { x = 33278, y = 31845 }, floors = { 10 } }, -- pz 306
	{ sub = 275, town = "Edron", from = { x = 33269, y = 31795 }, to = { x = 33274, y = 31799 }, floors = { 11 } }, -- pz 2
	{ sub = 302, town = "Gray Beach", from = { x = 33449, y = 31295 }, to = { x = 33472, y = 31310 }, floors = { 6 } }, -- pz 102
	{ sub = 302, town = "Gray Beach", from = { x = 33448, y = 31299 }, to = { x = 33454, y = 31304 }, floors = { 7 } }, -- pz 4
	{ sub = 302, town = "Gray Beach", from = { x = 33454, y = 31294 }, to = { x = 33460, y = 31299 }, floors = { 7 } }, -- pz 4
	{ sub = 302, town = "Gray Beach", from = { x = 33433, y = 31303 }, to = { x = 33459, y = 31329 }, floors = { 8 } }, -- pz 518
	{ sub = 302, town = "Gray Beach", from = { x = 33446, y = 31339 }, to = { x = 33465, y = 31357 }, floors = { 8 } }, -- pz 170
	{ sub = 302, town = "Gray Beach", from = { x = 33495, y = 31313 }, to = { x = 33531, y = 31338 }, floors = { 8 } }, -- pz 496
	{ sub = 302, town = "Gray Beach", from = { x = 33505, y = 31297 }, to = { x = 33526, y = 31313 }, floors = { 8 } }, -- pz 174
	{ sub = 302, town = "Gray Beach", from = { x = 33433, y = 31304 }, to = { x = 33459, y = 31330 }, floors = { 9 } }, -- pz 514
	{ sub = 302, town = "Gray Beach", from = { x = 33459, y = 31279 }, to = { x = 33489, y = 31312 }, floors = { 9 } }, -- house 611
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31331 }, to = { x = 33514, y = 31338 }, floors = { 9 } }, -- pz 12
	{ sub = 302, town = "Gray Beach", from = { x = 33465, y = 31282 }, to = { x = 33484, y = 31312 }, floors = { 10 } }, -- house 369
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31334 }, to = { x = 33514, y = 31341 }, floors = { 10 } }, -- pz 12
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31337 }, to = { x = 33514, y = 31344 }, floors = { 11 } }, -- pz 12
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31340 }, to = { x = 33514, y = 31347 }, floors = { 12 } }, -- pz 12
	{ sub = 302, town = "Gray Beach", from = { x = 33436, y = 31279 }, to = { x = 33440, y = 31285 }, floors = { 13 } }, -- pz 3
	{ sub = 302, town = "Gray Beach", from = { x = 33445, y = 31265 }, to = { x = 33451, y = 31272 }, floors = { 13 } }, -- pz 10
	{ sub = 302, town = "Gray Beach", from = { x = 33454, y = 31281 }, to = { x = 33454, y = 31283 }, floors = { 13 } }, -- pz 3
	{ sub = 302, town = "Gray Beach", from = { x = 33470, y = 31279 }, to = { x = 33470, y = 31279 }, floors = { 13 } }, -- pz 1
	{ sub = 302, town = "Gray Beach", from = { x = 33470, y = 31281 }, to = { x = 33470, y = 31281 }, floors = { 13 } }, -- pz 1
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31343 }, to = { x = 33514, y = 31350 }, floors = { 13 } }, -- pz 12
	{ sub = 302, town = "Gray Beach", from = { x = 33421, y = 31264 }, to = { x = 33472, y = 31296 }, floors = { 14 } }, -- pz 592
	{ sub = 302, town = "Gray Beach", from = { x = 33442, y = 31278 }, to = { x = 33448, y = 31286 }, floors = { 14 } }, -- pz 9
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31345 }, to = { x = 33514, y = 31353 }, floors = { 14 } }, -- pz 13
	{ sub = 302, town = "Gray Beach", from = { x = 33452, y = 31262 }, to = { x = 33458, y = 31268 }, floors = { 15 } }, -- pz 7
	{ sub = 302, town = "Gray Beach", from = { x = 33508, y = 31349 }, to = { x = 33514, y = 31355 }, floors = { 15 } }, -- pz 9
	{ sub = 357, town = "Issavi", from = { x = 33904, y = 31457 }, to = { x = 33911, y = 31467 }, floors = { 5 } }, -- pz 25
	{ sub = 357, town = "Issavi", from = { x = 33888, y = 31544 }, to = { x = 33900, y = 31552 }, floors = { 8 } }, -- house 45
	{ sub = 357, town = "Issavi", from = { x = 33901, y = 31534 }, to = { x = 33912, y = 31547 }, floors = { 8 } }, -- house 76
	{ sub = 272, town = "Kazordoon", from = { x = 32574, y = 31912 }, to = { x = 32626, y = 31949 }, floors = { 0 } }, -- pz 1139
	{ sub = 272, town = "Kazordoon", from = { x = 32591, y = 31912 }, to = { x = 32595, y = 31916 }, floors = { 0 } }, -- pz 1
	{ sub = 272, town = "Kazordoon", from = { x = 32616, y = 31917 }, to = { x = 32620, y = 31921 }, floors = { 1 } }, -- pz 1
	{ sub = 272, town = "Kazordoon", from = { x = 32647, y = 31930 }, to = { x = 32651, y = 31934 }, floors = { 1 } }, -- pz 1
	{ sub = 272, town = "Kazordoon", from = { x = 32640, y = 31913 }, to = { x = 32650, y = 31923 }, floors = { 2 } }, -- house 49
	{ sub = 272, town = "Kazordoon", from = { x = 32642, y = 31918 }, to = { x = 32666, y = 31938 }, floors = { 2 } }, -- house 249
	{ sub = 272, town = "Kazordoon", from = { x = 32644, y = 31904 }, to = { x = 32654, y = 31914 }, floors = { 2 } }, -- house 49
	{ sub = 272, town = "Kazordoon", from = { x = 32647, y = 31895 }, to = { x = 32657, y = 31905 }, floors = { 2 } }, -- house 49
	{ sub = 272, town = "Kazordoon", from = { x = 32649, y = 31886 }, to = { x = 32659, y = 31896 }, floors = { 2 } }, -- house 49
	{ sub = 272, town = "Kazordoon", from = { x = 32646, y = 31904 }, to = { x = 32650, y = 31908 }, floors = { 3 } }, -- pz 1
	{ sub = 272, town = "Kazordoon", from = { x = 32648, y = 31922 }, to = { x = 32666, y = 31939 }, floors = { 3 } }, -- house 170
	{ sub = 272, town = "Kazordoon", from = { x = 32576, y = 31946 }, to = { x = 32603, y = 31962 }, floors = { 5 } }, -- house 274
	{ sub = 272, town = "Kazordoon", from = { x = 32598, y = 31910 }, to = { x = 32622, y = 31926 }, floors = { 5 } }, -- house 198
	{ sub = 272, town = "Kazordoon", from = { x = 32614, y = 31918 }, to = { x = 32621, y = 31927 }, floors = { 5 } }, -- house 24
	{ sub = 272, town = "Kazordoon", from = { x = 32625, y = 31915 }, to = { x = 32636, y = 31926 }, floors = { 5 } }, -- npc:Sigurd 64
	{ sub = 272, town = "Kazordoon", from = { x = 32584, y = 31948 }, to = { x = 32603, y = 31963 }, floors = { 6 } }, -- house 192
	{ sub = 272, town = "Kazordoon", from = { x = 32615, y = 31941 }, to = { x = 32621, y = 31949 }, floors = { 7 } }, -- pz 15
	{ sub = 272, town = "Kazordoon", from = { x = 32628, y = 31883 }, to = { x = 32638, y = 31892 }, floors = { 7 } }, -- house 42
	{ sub = 272, town = "Kazordoon", from = { x = 32611, y = 31952 }, to = { x = 32629, y = 31967 }, floors = { 8 } }, -- house 152
	{ sub = 272, town = "Kazordoon", from = { x = 32599, y = 31953 }, to = { x = 32626, y = 31970 }, floors = { 9 } }, -- house 273
	{ sub = 272, town = "Kazordoon", from = { x = 32649, y = 31969 }, to = { x = 32651, y = 31969 }, floors = { 9 } }, -- pz 3
	{ sub = 272, town = "Kazordoon", from = { x = 32606, y = 31952 }, to = { x = 32626, y = 31967 }, floors = { 10 } }, -- house 187
	{ sub = 272, town = "Kazordoon", from = { x = 32652, y = 31953 }, to = { x = 32667, y = 31963 }, floors = { 15 } }, -- pz 78
	{ sub = 312, town = "Liberty Bay", from = { x = 32385, y = 32816 }, to = { x = 32401, y = 32830 }, floors = { 2 } }, -- pz 96
	{ sub = 312, town = "Liberty Bay", from = { x = 32344, y = 32837 }, to = { x = 32361, y = 32849 }, floors = { 5 } }, -- house 125
	{ sub = 312, town = "Liberty Bay", from = { x = 32340, y = 32815 }, to = { x = 32354, y = 32827 }, floors = { 6 } }, -- house 99
	{ sub = 312, town = "Liberty Bay", from = { x = 32344, y = 32837 }, to = { x = 32361, y = 32849 }, floors = { 6 } }, -- house 126
	{ sub = 312, town = "Liberty Bay", from = { x = 32279, y = 32880 }, to = { x = 32291, y = 32904 }, floors = { 7 } }, -- pz 161
	{ sub = 312, town = "Liberty Bay", from = { x = 32340, y = 32815 }, to = { x = 32354, y = 32827 }, floors = { 7 } }, -- house 99
	{ sub = 312, town = "Liberty Bay", from = { x = 32344, y = 32837 }, to = { x = 32365, y = 32853 }, floors = { 7 } }, -- house 204
	{ sub = 312, town = "Liberty Bay", from = { x = 32348, y = 32852 }, to = { x = 32354, y = 32860 }, floors = { 7 } }, -- pz 7
	{ sub = 312, town = "Liberty Bay", from = { x = 32356, y = 32897 }, to = { x = 32362, y = 32903 }, floors = { 7 } }, -- pz 9
	{ sub = 312, town = "Liberty Bay", from = { x = 32240, y = 32888 }, to = { x = 32248, y = 32897 }, floors = { 8 } }, -- pz 77
	{ sub = 312, town = "Liberty Bay", from = { x = 32259, y = 32907 }, to = { x = 32268, y = 32915 }, floors = { 8 } }, -- pz 73
	{ sub = 312, town = "Liberty Bay", from = { x = 32331, y = 32830 }, to = { x = 32347, y = 32845 }, floors = { 8 } }, -- pz 96
	{ sub = 312, town = "Liberty Bay", from = { x = 32244, y = 32890 }, to = { x = 32250, y = 32897 }, floors = { 9 } }, -- pz 42
	{ sub = 312, town = "Liberty Bay", from = { x = 32256, y = 32908 }, to = { x = 32267, y = 32918 }, floors = { 9 } }, -- pz 41
	{ sub = 312, town = "Liberty Bay", from = { x = 32269, y = 32871 }, to = { x = 32273, y = 32874 }, floors = { 9 } }, -- pz 20
	{ sub = 312, town = "Liberty Bay", from = { x = 32288, y = 32810 }, to = { x = 32292, y = 32814 }, floors = { 10 } }, -- pz 1
	{ sub = 312, town = "Liberty Bay", from = { x = 32296, y = 32793 }, to = { x = 32296, y = 32793 }, floors = { 11 } }, -- pz 1
	{ sub = 312, town = "Liberty Bay", from = { x = 32309, y = 32811 }, to = { x = 32309, y = 32811 }, floors = { 12 } }, -- pz 1
	{ sub = 309, town = "Port Hope", from = { x = 32608, y = 32765 }, to = { x = 32619, y = 32776 }, floors = { 5 } }, -- house 64
	{ sub = 309, town = "Port Hope", from = { x = 32641, y = 32756 }, to = { x = 32652, y = 32770 }, floors = { 5 } }, -- house 88
	{ sub = 309, town = "Port Hope", from = { x = 32653, y = 32748 }, to = { x = 32663, y = 32758 }, floors = { 5 } }, -- house 49
	{ sub = 309, town = "Port Hope", from = { x = 32663, y = 32739 }, to = { x = 32674, y = 32750 }, floors = { 5 } }, -- house 64
	{ sub = 309, town = "Port Hope", from = { x = 32608, y = 32765 }, to = { x = 32619, y = 32776 }, floors = { 6 } }, -- house 64
	{ sub = 309, town = "Port Hope", from = { x = 32622, y = 32764 }, to = { x = 32639, y = 32774 }, floors = { 6 } }, -- house 98
	{ sub = 309, town = "Port Hope", from = { x = 32631, y = 32777 }, to = { x = 32647, y = 32785 }, floors = { 6 } }, -- house 65
	{ sub = 309, town = "Port Hope", from = { x = 32641, y = 32756 }, to = { x = 32652, y = 32770 }, floors = { 6 } }, -- house 88
	{ sub = 309, town = "Port Hope", from = { x = 32653, y = 32748 }, to = { x = 32663, y = 32758 }, floors = { 6 } }, -- house 49
	{ sub = 309, town = "Port Hope", from = { x = 32663, y = 32739 }, to = { x = 32674, y = 32750 }, floors = { 6 } }, -- house 64
	{ sub = 309, town = "Port Hope", from = { x = 32666, y = 32752 }, to = { x = 32675, y = 32761 }, floors = { 6 } }, -- house 36
	{ sub = 309, town = "Port Hope", from = { x = 32667, y = 32766 }, to = { x = 32677, y = 32775 }, floors = { 6 } }, -- house 42
	{ sub = 309, town = "Port Hope", from = { x = 32669, y = 32775 }, to = { x = 32678, y = 32784 }, floors = { 6 } }, -- house 36
	{ sub = 309, town = "Port Hope", from = { x = 32675, y = 32748 }, to = { x = 32684, y = 32757 }, floors = { 6 } }, -- house 36
	{ sub = 309, town = "Port Hope", from = { x = 32686, y = 32750 }, to = { x = 32694, y = 32758 }, floors = { 6 } }, -- house 25
	{ sub = 309, town = "Port Hope", from = { x = 32675, y = 32773 }, to = { x = 32684, y = 32785 }, floors = { 7 } }, -- pz 51
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31097 }, to = { x = 32301, y = 31110 }, floors = { 0 } }, -- house 68
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31096 }, to = { x = 32295, y = 31110 }, floors = { 1 } }, -- house 50
	{ sub = 298, town = "Svargrond", from = { x = 32293, y = 31096 }, to = { x = 32301, y = 31105 }, floors = { 1 } }, -- house 28
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31096 }, to = { x = 32305, y = 31109 }, floors = { 2 } }, -- house 143
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31096 }, to = { x = 32306, y = 31110 }, floors = { 3 } }, -- house 156
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31096 }, to = { x = 32305, y = 31110 }, floors = { 4 } }, -- house 153
	{ sub = 298, town = "Svargrond", from = { x = 32321, y = 31140 }, to = { x = 32331, y = 31152 }, floors = { 4 } }, -- house 63
	{ sub = 298, town = "Svargrond", from = { x = 32186, y = 31141 }, to = { x = 32198, y = 31153 }, floors = { 5 } }, -- house 79
	{ sub = 298, town = "Svargrond", from = { x = 32286, y = 31096 }, to = { x = 32305, y = 31110 }, floors = { 5 } }, -- house 154
	{ sub = 298, town = "Svargrond", from = { x = 32321, y = 31140 }, to = { x = 32331, y = 31152 }, floors = { 5 } }, -- house 63
	{ sub = 298, town = "Svargrond", from = { x = 32186, y = 31141 }, to = { x = 32198, y = 31153 }, floors = { 6 } }, -- house 81
	{ sub = 298, town = "Svargrond", from = { x = 32190, y = 31127 }, to = { x = 32204, y = 31137 }, floors = { 6 } }, -- house 77
	{ sub = 298, town = "Svargrond", from = { x = 32194, y = 31136 }, to = { x = 32207, y = 31148 }, floors = { 6 } }, -- house 75
	{ sub = 298, town = "Svargrond", from = { x = 32321, y = 31140 }, to = { x = 32331, y = 31154 }, floors = { 6 } }, -- house 75
	{ sub = 298, town = "Svargrond", from = { x = 32189, y = 31178 }, to = { x = 32193, y = 31182 }, floors = { 7 } }, -- pz 1
	{ sub = 298, town = "Svargrond", from = { x = 32190, y = 31127 }, to = { x = 32204, y = 31137 }, floors = { 7 } }, -- house 77
	{ sub = 298, town = "Svargrond", from = { x = 32194, y = 31118 }, to = { x = 32207, y = 31129 }, floors = { 7 } }, -- house 65
	{ sub = 298, town = "Svargrond", from = { x = 32194, y = 31136 }, to = { x = 32207, y = 31148 }, floors = { 7 } }, -- house 75
	{ sub = 298, town = "Svargrond", from = { x = 32205, y = 31125 }, to = { x = 32220, y = 31140 }, floors = { 7 } }, -- pz 113
	{ sub = 298, town = "Svargrond", from = { x = 32226, y = 31147 }, to = { x = 32241, y = 31164 }, floors = { 7 } }, -- house 150
	{ sub = 298, town = "Svargrond", from = { x = 32187, y = 31177 }, to = { x = 32204, y = 31190 }, floors = { 8 } }, -- pz 117
	{ sub = 298, town = "Svargrond", from = { x = 32204, y = 31126 }, to = { x = 32221, y = 31138 }, floors = { 8 } }, -- pz 126
	{ sub = 298, town = "Svargrond", from = { x = 32241, y = 31111 }, to = { x = 32254, y = 31128 }, floors = { 8 } }, -- house 139
	{ sub = 298, town = "Svargrond", from = { x = 32256, y = 31095 }, to = { x = 32260, y = 31100 }, floors = { 10 } }, -- pz 2
	{ sub = 298, town = "Svargrond", from = { x = 32216, y = 31167 }, to = { x = 32216, y = 31168 }, floors = { 11 } }, -- pz 2
	{ sub = 28, town = "Thais", from = { x = 32289, y = 32289 }, to = { x = 32296, y = 32296 }, floors = { 5 } }, -- pz 16
	{ sub = 28, town = "Thais", from = { x = 32373, y = 32255 }, to = { x = 32396, y = 32278 }, floors = { 5 } }, -- house 224
	{ sub = 28, town = "Thais", from = { x = 32340, y = 32191 }, to = { x = 32353, y = 32215 }, floors = { 6 } }, -- house 183
	{ sub = 28, town = "Thais", from = { x = 32373, y = 32255 }, to = { x = 32395, y = 32278 }, floors = { 6 } }, -- house 211
	{ sub = 28, town = "Thais", from = { x = 32300, y = 32163 }, to = { x = 32306, y = 32167 }, floors = { 7 } }, -- pz 3
	{ sub = 28, town = "Thais", from = { x = 32304, y = 32201 }, to = { x = 32316, y = 32225 }, floors = { 7 } }, -- pz 163
	{ sub = 28, town = "Thais", from = { x = 32341, y = 32191 }, to = { x = 32354, y = 32214 }, floors = { 7 } }, -- house 168
	{ sub = 28, town = "Thais", from = { x = 32390, y = 32173 }, to = { x = 32402, y = 32182 }, floors = { 7 } }, -- house 54
	{ sub = 28, town = "Thais", from = { x = 32413, y = 32255 }, to = { x = 32423, y = 32269 }, floors = { 7 } }, -- house 75
	{ sub = 28, town = "Thais", from = { x = 32288, y = 32265 }, to = { x = 32300, y = 32274 }, floors = { 8 } }, -- house 54
	{ sub = 28, town = "Thais", from = { x = 32288, y = 32273 }, to = { x = 32308, y = 32282 }, floors = { 8 } }, -- house 102
	{ sub = 28, town = "Thais", from = { x = 32306, y = 32207 }, to = { x = 32316, y = 32216 }, floors = { 8 } }, -- pz 40
	{ sub = 28, town = "Thais", from = { x = 32314, y = 32258 }, to = { x = 32318, y = 32262 }, floors = { 8 } }, -- pz 1
	{ sub = 28, town = "Thais", from = { x = 32314, y = 32265 }, to = { x = 32321, y = 32270 }, floors = { 8 } }, -- npc:Henricus 45
	{ sub = 28, town = "Thais", from = { x = 32315, y = 32205 }, to = { x = 32325, y = 32211 }, floors = { 8 } }, -- npc:Dorian 32
	{ sub = 28, town = "Thais", from = { x = 32317, y = 32259 }, to = { x = 32322, y = 32263 }, floors = { 8 } }, -- pz 2
	{ sub = 28, town = "Thais", from = { x = 32321, y = 32264 }, to = { x = 32331, y = 32271 }, floors = { 8 } }, -- house 28
	{ sub = 28, town = "Thais", from = { x = 32326, y = 32190 }, to = { x = 32338, y = 32203 }, floors = { 8 } }, -- pz 61
	{ sub = 28, town = "Thais", from = { x = 32334, y = 32205 }, to = { x = 32339, y = 32210 }, floors = { 8 } }, -- npc:Gamel 36
	{ sub = 28, town = "Thais", from = { x = 32339, y = 32219 }, to = { x = 32361, y = 32236 }, floors = { 8 } }, -- pz 226
	{ sub = 28, town = "Thais", from = { x = 32341, y = 32191 }, to = { x = 32356, y = 32210 }, floors = { 8 } }, -- house 192
	{ sub = 28, town = "Thais", from = { x = 32374, y = 32227 }, to = { x = 32383, y = 32237 }, floors = { 8 } }, -- house 42
	{ sub = 28, town = "Thais", from = { x = 32384, y = 32188 }, to = { x = 32394, y = 32201 }, floors = { 8 } }, -- pz 70
	{ sub = 28, town = "Thais", from = { x = 32396, y = 32242 }, to = { x = 32410, y = 32251 }, floors = { 8 } }, -- house 65
	{ sub = 28, town = "Thais", from = { x = 32311, y = 32241 }, to = { x = 32341, y = 32276 }, floors = { 9 } }, -- pz 582
	{ sub = 28, town = "Thais", from = { x = 32324, y = 32166 }, to = { x = 32342, y = 32185 }, floors = { 9 } }, -- pz 176
	{ sub = 28, town = "Thais", from = { x = 32381, y = 32188 }, to = { x = 32443, y = 32214 }, floors = { 9 } }, -- pz 808
	{ sub = 28, town = "Thais", from = { x = 32388, y = 32151 }, to = { x = 32396, y = 32158 }, floors = { 9 } }, -- house 20
	{ sub = 28, town = "Thais", from = { x = 32389, y = 32243 }, to = { x = 32411, y = 32257 }, floors = { 9 } }, -- house 209
	{ sub = 28, town = "Thais", from = { x = 32416, y = 32254 }, to = { x = 32432, y = 32272 }, floors = { 9 } }, -- house 161
	{ sub = 28, town = "Thais", from = { x = 32414, y = 32261 }, to = { x = 32434, y = 32274 }, floors = { 10 } }, -- house 137
	{ sub = 28, town = "Thais", from = { x = 32335, y = 32262 }, to = { x = 32351, y = 32277 }, floors = { 11 } }, -- pz 142
	{ sub = 28, town = "Thais", from = { x = 32443, y = 32238 }, to = { x = 32444, y = 32238 }, floors = { 11 } }, -- pz 2
	{ sub = 28, town = "Thais", from = { x = 32362, y = 32177 }, to = { x = 32375, y = 32186 }, floors = { 13 } }, -- pz 59
	{ sub = 28, town = "Thais", from = { x = 32358, y = 32228 }, to = { x = 32372, y = 32241 }, floors = { 15 } }, -- pz 110
	{ sub = 28, town = "Thais", from = { x = 32406, y = 32153 }, to = { x = 32410, y = 32157 }, floors = { 15 } }, -- pz 1
	{ sub = 276, town = "Venore", from = { x = 32951, y = 32070 }, to = { x = 32965, y = 32083 }, floors = { 5 } }, -- pz 86
	{ sub = 276, town = "Venore", from = { x = 33050, y = 32093 }, to = { x = 33056, y = 32098 }, floors = { 6 } }, -- npc:Rafzan 23
	{ sub = 276, town = "Venore", from = { x = 32942, y = 32015 }, to = { x = 32969, y = 32029 }, floors = { 7 } }, -- pz 189
	{ sub = 276, town = "Venore", from = { x = 32951, y = 32070 }, to = { x = 32966, y = 32084 }, floors = { 7 } }, -- pz 132
	{ sub = 299, town = "Yalahar", from = { x = 32797, y = 31262 }, to = { x = 32809, y = 31283 }, floors = { 7 } }, -- pz 160
	{ sub = 299, town = "Yalahar", from = { x = 32812, y = 31261 }, to = { x = 32822, y = 31284 }, floors = { 7 } }, -- pz 123
	{ sub = 299, town = "Yalahar", from = { x = 32842, y = 31293 }, to = { x = 32854, y = 31307 }, floors = { 7 } }, -- npc:Iriana 115
	{ sub = 299, town = "Yalahar", from = { x = 32859, y = 31325 }, to = { x = 32861, y = 31326 }, floors = { 7 } }, -- npc:Armenius 6
	{ sub = 299, town = "Yalahar", from = { x = 32842, y = 31250 }, to = { x = 32842, y = 31250 }, floors = { 8 } }, -- pz 1
	{ sub = 299, town = "Yalahar", from = { x = 32756, y = 31243 }, to = { x = 32760, y = 31247 }, floors = { 9 } }, -- pz 1
}

local function floorMask(list)
	local seen, mask = {}, 0
	for _, z in ipairs(list or {}) do
		if z >= 0 and z <= 15 and not seen[z] then
			seen[z] = true
			mask = mask + 2 ^ z
		end
	end
	return mask
end
WorldAreas.floorMask = floorMask

-- Fed by discovery_system.lua with its SUBAREA_LIST (finalized defs: rects flat, extra boxes,
-- floors list, approx flag). Rebuilds the C++ index from scratch (safe on /reload scripts).
function WorldAreas.register(defs)
	if not Game.worldAreaAdd then
		logger.warn("[WORLD_AREA] Game.worldAreaAdd missing (old binary): area music and city ambience stay off")
		return false
	end
	Game.worldAreaReset()
	local added, boxes = 0, 0
	for _, def in ipairs(defs) do
		if Game.worldAreaAdd(def.id, def.mainArea or 0, def.name or "", floorMask(def.floors), def.approx and true or false, def.rects or {}) then
			added = added + 1
		end
		for _, e in ipairs(def.extra or {}) do
			if Game.worldAreaAddBox(def.id, e.x1, e.y1, e.x2, e.y2, floorMask(e.floors), false) then
				boxes = boxes + 1
			end
		end
	end
	local cities = 0
	for subId in pairs(WorldAreas.CITIES) do
		if Game.worldAreaSetCity(subId, true) then
			cities = cities + 1
		else
			logger.warn("[WORLD_AREA] city subarea {} ({}) is not in the discovery geometry", subId, WorldAreas.CITIES[subId])
		end
	end
	local cityBoxes = 0
	for _, b in ipairs(WorldAreas.CITY_BOXES) do
		if Game.worldAreaAddBox(b.sub, b.from.x, b.from.y, b.to.x, b.to.y, floorMask(b.floors), true) then
			cityBoxes = cityBoxes + 1
		else
			logger.warn("[WORLD_AREA] city box for {} needs subarea {}, which is not registered", b.town, b.sub)
		end
	end
	local n, tiles = Game.worldAreaBuild()
	logger.info("[WORLD_AREA] registered areas={} extraBoxes={} cities={} cityBoxes={} (index areas={} rasterTiles={})", added, boxes, cities, cityBoxes, n, tiles)
	WorldAreas.ready = true
	return true
end

-- Data check: every town temple should be "city". Run at startup (towns come from the map, loaded
-- after the scripts).
function WorldAreas.checkCoverage()
	local total, inCity, missing = 0, 0, {}
	for _, town in ipairs(Game.getTowns()) do
		local pos = town:getTemplePosition()
		if pos and pos.x > 0 then
			total = total + 1
			local a = Game.getWorldArea(pos)
			if a and a.city then
				inCity = inCity + 1
			else
				missing[#missing + 1] = string.format("%s(%d,%d,%d)", town:getName(), pos.x, pos.y, pos.z)
			end
		end
	end
	logger.info("[WORLD_AREA] coverage temples_in_city={}/{} outside: {}", inCity, total, #missing > 0 and table.concat(missing, " ") or "-")
end

local function inBox(pos, b)
	if pos.x < b.from.x or pos.x > b.to.x or pos.y < b.from.y or pos.y > b.to.y then
		return false
	end
	for _, z in ipairs(b.floors) do
		if z == pos.z then
			return true
		end
	end
	return false
end

-- Track for a position: trackId, areaKey, label (nil when the position has no music).
-- areaKey identifies "the area" for arrival detection (a box, a subarea with its own track, or a
-- main area), so walking between two subareas of one main area is not a new arrival.
function WorldAreas.musicAt(pos)
	for _, b in ipairs(WorldAreas.MUSIC_BOXES) do
		if inBox(pos, b) then
			return b.track, "box:" .. b.name, b.name
		end
	end
	local a = Game.getWorldArea(pos)
	if not a then
		return nil, nil, nil, nil
	end
	local subTrack = WorldAreas.MUSIC_BY_SUB[a.subId]
	if subTrack then
		return subTrack, "sub:" .. a.subId, a.name, a
	end
	local mainTrack = WorldAreas.MUSIC_BY_MAIN[a.mainId]
	if mainTrack then
		return mainTrack, "main:" .. a.mainId, a.name, a
	end
	return nil, "main:" .. a.mainId, a.name, a
end
