#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <vector>

#include "common/math/coordinate.h"
#include "common/protocol/client/message/message.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/command_handlers/inventory_handlers.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "server/infrastructure/network/clients_monitor.h"

using infrastructure::net::ClientsMonitor;
using Protocol::Client::Message::TileAction;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using Protocol::Client::Message::MessageBase;
using Protocol::Client::Message::Opcode;

namespace
{
const core::ItemId CONSUMABLE{ "food" };

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<domain::item::Item>{
		{ CONSUMABLE, "Food", domain::item::ItemCategory::Crop, 10,
		  true, true },
	} };
}

std::shared_ptr<MessageBase> make_message(const Opcode opcode)
{
	return std::make_shared<MessageBase>(opcode);
}
} // namespace

// Comprueba que el handler procese el comando de uso sobre el objeto seleccionado.
TEST(InventoryCommandHandlerTest, UsesTheSelectedItem)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 7 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService inventory{ players, items };

	infrastructure::game::CommandHandler handler;
	ClientsMonitor monitor;
	infrastructure::game::InventoryHandlers::register_handlers(
		handler, monitor, inventory);

	(void)inventory.add_item(player.get_id(), CONSUMABLE, 2, Quality::BASE);
	ASSERT_TRUE(inventory.select_slot(player.get_id(), 0));

	handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		player.get_id(),
		std::nullopt,
		std::make_shared<TileAction>(Opcode::USE_ITEM,
					     math::Coordinate{ 0, 0 }),
	});

	EXPECT_EQ(player.get_inventory().count(CONSUMABLE), 1);
}

// Comprueba que mensajes sin una carga útil reconocida no ejecuten acciones.
TEST(InventoryCommandHandlerTest, IgnoresMessagesWithoutAvailablePayload)
{
	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 7 },
				   tests::make_character("Player"));
	ItemRegistry items = make_registry();
	InventoryService inventory{ players, items };

	infrastructure::game::CommandHandler handler;
	ClientsMonitor monitor;
	infrastructure::game::InventoryHandlers::register_handlers(
		handler, monitor, inventory);

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		player.get_id(),
		std::nullopt,
		make_message(Opcode::SELECT_SLOT),
	}));

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		player.get_id(),
		std::nullopt,
		make_message(Opcode::MOVE_ITEM),
	}));

	EXPECT_EQ(player.get_selected_slot(), 0U);
}

// Comprueba que los mensajes de inventario para jugadores inexistentes se ignoren.
TEST(InventoryCommandHandlerTest, IgnoresUnknownPlayers)
{
	tests::FakePlayerManager players;
	ItemRegistry items = make_registry();
	InventoryService inventory{ players, items };

	infrastructure::game::CommandHandler handler;
	ClientsMonitor monitor;
	infrastructure::game::InventoryHandlers::register_handlers(
		handler, monitor, inventory);

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		core::PlayerId{ 99 },
		std::nullopt,
		std::make_shared<TileAction>(Opcode::USE_ITEM,
					     math::Coordinate{ 0, 0 }),
	}));
}
