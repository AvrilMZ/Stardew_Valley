#include "server/application/command/move_item_cmd.h"
#include "server/application/command/select_slot_cmd.h"
#include "server/application/command/start_movement_cmd.h"
#include "server/application/command/stop_movement_cmd.h"

#include <gtest/gtest.h>

#include <vector>

#include "tests/server/support/fake_player_manager.h"

using application::command::MoveItemCommand;
using application::command::SelectSlotCommand;
using application::command::StartMovementCommand;
using application::command::StopMovementCommand;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::player::Player;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::ItemId ITEM{ "item" };
} // namespace

class CommandObjectsTest : public ::testing::Test {
    protected:
	tests::FakePlayerManager players;
	ItemRegistry items{ std::vector<Item>{
		{ ITEM, "Item", ItemCategory::Material, 5, false, false },
	} };
	InventoryService inventory{ players, items };
	Player &player = players.add(PLAYER, "Player");
};

// Comprueba que empezar a mover cambie la dirección y el estado de movimiento.
TEST_F(CommandObjectsTest, StartMovementSetsDirectionAndMoving)
{
	StartMovementCommand(players, PLAYER, core::Direction::West).execute();

	EXPECT_EQ(player.get_direction(), core::Direction::West);
	EXPECT_TRUE(player.get_movement().is_moving);

	StartMovementCommand(players, core::PlayerId{ 99 },
			     core::Direction::North)
		.execute();
	EXPECT_EQ(player.get_direction(), core::Direction::West);
}

// Comprueba que dejar de mover detenga al jugador sin cambiar su dirección.
TEST_F(CommandObjectsTest, StopMovementClearsMovingOnly)
{
	StartMovementCommand(players, PLAYER, core::Direction::East).execute();
	StopMovementCommand(players, PLAYER).execute();

	EXPECT_FALSE(player.get_movement().is_moving);
	EXPECT_EQ(player.get_direction(), core::Direction::East);

	StopMovementCommand(players, core::PlayerId{ 99 }).execute();
	EXPECT_FALSE(player.get_movement().is_moving);
}

// Comprueba que seleccionar un espacio inválido no altere la selección actual.
TEST_F(CommandObjectsTest, SelectSlotChangesOnlyValidSlots)
{
	SelectSlotCommand(PLAYER, inventory, 4).execute();
	EXPECT_EQ(player.get_selected_slot(), 4U);

	SelectSlotCommand(PLAYER, inventory, 99).execute();
	EXPECT_EQ(player.get_selected_slot(), 4U);
}

// Comprueba que mover un item vacíe el origen y llene el destino.
TEST_F(CommandObjectsTest, MoveItemRelocatesTheStack)
{
	(void)player.get_inventory().add({ ITEM, 3, Quality::BASE }, 5);
	ASSERT_EQ(player.get_inventory().at(0).quantity, 3);

	MoveItemCommand(PLAYER, inventory, 0, 6).execute();

	EXPECT_TRUE(player.get_inventory().at(0).empty());
	EXPECT_EQ(player.get_inventory().at(6).quantity, 3);
}
