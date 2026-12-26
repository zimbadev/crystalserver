////////////////////////////////////////////////////////////////////////
// Crystal Server - an opensource roleplaying game
////////////////////////////////////////////////////////////////////////
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////

#pragma once

#include "game/movement/position.hpp"

// "Which Cyclopedia area is this tile in", answered in O(1).
//
// The data is not defined here. It is the Discovery System's geometry (the client's own
// subarea masks, data/scripts/discovery_geometry.lua + the per-subarea overrides in
// discovery_system.lua): the same footprints that print "You have entered/left <subarea>".
// discovery_system.lua pushes every subarea through WorldAreas.register()
// (data/scripts/lib/world_areas.lua), which adds the city flags and the city boxes for town
// parts the masks do not cover (temples, depots and shops underground), then calls build().
//
// Users: area music (data/scripts/globalevents/area_music.lua) and city ambience
// (data-global/scripts/custom/ambient_sounds.lua), both through Game.getWorldArea(pos).
//
// Lookup order matches DiscoverySystem.findSubarea: exact client footprints (rasterised,
// mutually disjoint) on their floors, then box extras (city boxes, per-subarea extra boxes),
// then the approximate underground boxes. A city box wins over a non-city footprint
// (Kazordoon's upper floors and Carlin's harbour flats sit on "Surroundings" pixels), so
// find() and isCity() agree there. Boxes are bucketed on a 64x64 grid (~300 city boxes).
class WorldAreas {
public:
	struct Area {
		uint16_t subId = 0;
		uint16_t mainId = 0;
		uint16_t floors = 0; // bit z = counts as inside on floor z
		bool approx = false;
		bool city = false;
		uint32_t tiles = 0; // raster tiles (2D) of the exact footprint
		std::string name;
	};

	static WorldAreas &getInstance();

	void clear();
	// Returns false when subId is already registered (first registration wins, as in Lua).
	bool addArea(uint16_t subId, uint16_t mainId, const std::string &name, uint16_t floors, bool approx, const std::vector<uint16_t> &rectsFlat);
	// A box attached to an existing area: find() reports that area inside it; city = the box
	// counts as city even when the area as a whole does not (a temple room under a mountain).
	bool addBox(uint16_t subId, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t floors, bool city);
	bool setCity(uint16_t subId, bool city);
	void build();

	const Area* find(const Position &pos) const;
	bool isCity(const Position &pos) const;
	const Area* bySubId(uint16_t subId) const;

	bool ready() const {
		return ready_;
	}
	uint32_t generation() const {
		return generation_;
	}
	size_t areaCount() const {
		return areas_.size();
	}
	size_t boxCount() const {
		return boxes_.size();
	}
	size_t blockCount() const {
		return blocks_.size();
	}
	uint64_t rasterTiles() const {
		return rasterTiles_;
	}

private:
	struct Box {
		uint16_t x1, y1, x2, y2;
		uint16_t floors;
		uint16_t areaIdx; // index into areas_
		bool city;
		bool approx;
	};
	static constexpr uint32_t GRID_SHIFT = 6; // 64x64 tiles per box bucket
	static uint32_t gridKey(uint32_t gx, uint32_t gy) {
		return (gx << 16) | gy;
	}
	static void bucket(std::unordered_map<uint32_t, std::vector<uint16_t>> &grid, const Box &b, uint16_t idx);
	const Box* firstBox(const std::unordered_map<uint32_t, std::vector<uint16_t>> &grid, const std::vector<Box> &list, const Position &pos) const;
	static constexpr uint32_t BLOCK_SHIFT = 5; // 32x32 tiles per raster block
	static constexpr uint32_t BLOCK_SIZE = 1u << BLOCK_SHIFT;
	using Block = std::array<uint16_t, BLOCK_SIZE * BLOCK_SIZE>; // areaIdx + 1, 0 = none

	static uint32_t blockKey(uint16_t x, uint16_t y) {
		return (static_cast<uint32_t>(x >> BLOCK_SHIFT) << 16) | static_cast<uint32_t>(y >> BLOCK_SHIFT);
	}
	uint16_t rasterAt(uint16_t x, uint16_t y) const;

	std::vector<Area> areas_;
	std::vector<std::vector<uint16_t>> pendingRects_; // per area, consumed by build()
	std::unordered_map<uint16_t, uint16_t> bySub_;
	std::vector<Box> boxes_;
	std::vector<Box> cityBoxes_;
	std::unordered_map<uint32_t, std::vector<uint16_t>> boxGrid_; // grid cell -> boxes_ indices (list order)
	std::unordered_map<uint32_t, std::vector<uint16_t>> cityGrid_; // grid cell -> cityBoxes_ indices
	std::unordered_map<uint32_t, std::unique_ptr<Block>> blocks_;
	uint64_t rasterTiles_ = 0;
	uint32_t generation_ = 0;
	bool ready_ = false;
};

inline WorldAreas &g_worldAreas() {
	return WorldAreas::getInstance();
}
