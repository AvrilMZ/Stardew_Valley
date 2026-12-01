#include "server/infrastructure/game/command_handlers/interaction_handlers.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <vector>

#include "common/protocol/client/message/message.h"
#include "common/protocol/client/message/msg_gift_response.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_sleep_confirm.h"
#include "common/protocol/server/message/msg_gift_cancelled.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "server/application/animal/animal_registry.h"
#include "server/application/animal/animal_service.h"
#include "server/application/community/community_center_service.h"
#include "../../../../server/application/decoration/common_chest_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/market/market_service.h"
#include "server/application/player/player_initializer.h"
#include "server/application/player/player_manager.h"
#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/domain/config/game_config.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/time/game_clock.h"
#include "server/domain/time/game_time.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::ClientRequest;
using application::chest::CommonChestService;
using application::community::CommunityCenterService;
using application::day::DayService;
using application::inventory::InventoryService;
using application::item::ItemRegistry;
using application::market::MarketService;
using application::player::PlayerInitializer;
using application::player::PlayerManager;
using application::time::TimeEvents;
using application::time::TimeService;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::time::GameClock;
using domain::time::GameTime;
using domain::world::MapType;
using domain::world::World;
using infrastructure::game::CommandHandler;
using infrastructure::game::InteractionHandlers;
using infrastructure::game::InteractionServices;
using infrastructure::net::ClientsMonitor;
using Protocol::Client::Message::GiftResponse;
using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::TileAction;
using Protocol::Server::Message::ChatUpdate;
using Protocol::Server::Message::GiftCancelled;
using Protocol::Server::Message::GiftOffer;
using ServerMsg = ClientsMonitor::ServerMsg;
using MsgQueue = Queue<std::shared_ptr<ServerMsg> >;

namespace
{
const core::PlayerId GIVER{ 1 };
const core::PlayerId TARGET{ 2 };
const core::MapId TOWN{ 0 };
const core::MapId FARM{ 10 };
const core::ItemId APPLE{ "apple" };
const core::ItemId MILK{ "milk" };
const core::ItemId EGG{ "egg" };
} // namespace

class InteractionHandlersTest : public ::testing::Test {
    protected:
	World world{ 4.0 };
	ItemRegistry items{ std::vector<Item>{
		{ APPLE, "Apple", ItemCategory::Crop, 20, true, true },
	} };
	PlayerInitializer initializer{ items, std::vector<core::ItemId>{}, 0,
				       0 };
	PlayerManager players{ world, initializer };
	InventoryService inventory{ players, items };
	TimeEvents events;
	GameConfig config;
	CommonChestService common_chests{ world, inventory,
					  config.player.interaction_radius };
	TimeService time{ GameClock{ GameTime{}, 1.0 }, events };
	DayService day{ time, events, players, world, config };
	MarketService market{ players, items, config, {} };
	CommunityCenterService community{ players, items, {}, config };
	ClientsMonitor monitor;
	MsgQueue giver_messages;
	MsgQueue target_messages;
	InteractionHandlers interactions;
	CommandHandler handler;

	InteractionHandlersTest()
	{
		world.add_map(
			tests::walkable_map(TOWN, "Town", 6, 6, MapType::Town));
		auto &giver = players.add(GIVER, tests::make_character("Giver"));
		auto &target = players.add(TARGET, tests::make_character("Target"));
		giver.set_position({ TOWN, { 1, 1 } });
		target.set_position({ TOWN, { 2, 1 } });
		monitor.add_client_queue(GIVER, giver_messages);
		monitor.add_client_queue(TARGET, target_messages);

		interactions.register_handlers(
			handler,
			InteractionServices{ .day_service = day,
					     .world = world,
					     .market = market,
					     .monitor = monitor,
					     .common_chests = &common_chests,
					     .community = &community,
					     .inventory = &inventory,
					     .config = config });
	}

	void give_selected_apple()
	{
		ASSERT_EQ(players.find(GIVER)->get_inventory().add({ APPLE, 2, Quality::BASE }, 20), 0);
		ASSERT_TRUE(inventory.select_slot(GIVER, 0));
	}

	// Inicia una oferta y devuelve su identificador.
	std::uint32_t offer_gift()
	{
		give_selected_apple();
		handler.handle(ClientRequest{
			ClientRequest::Type::Message, GIVER, std::nullopt,
			std::make_shared<TileAction>(Opcode::INTERACT,
						     math::Coordinate{ 2, 1 }) });

		std::shared_ptr<ServerMsg> message;
		EXPECT_TRUE(target_messages.try_pop(message));
		const auto *offer = dynamic_cast<const GiftOffer *>(message.get());
		EXPECT_NE(offer, nullptr);
		return offer == nullptr ? 0 : offer->get_offer_id();
	}

	void respond(const std::uint32_t offer_id, const bool accepted)
	{
		handler.handle(ClientRequest{
			ClientRequest::Type::Message, TARGET, std::nullopt,
			std::make_shared<GiftResponse>(offer_id, accepted) });
	}
};

// El clic sobre la propia tile también sirve para dormir: con el jugador
// junto a la cama, el cliente puede resolver el clic a la entidad móvil.
TEST_F(InteractionHandlersTest, SleepConfirmAcceptsClickOnPlayerTile)
{
	domain::world::Map *town = world.find_map(TOWN);
	ASSERT_NE(town, nullptr);
	const core::PlaceableId bed_id{ 99 };
	ASSERT_TRUE(town->add_placeable(std::make_unique<domain::decoration::Bed>(
		bed_id, core::ItemId{ "bed" },
		domain::world::MapPosition{ TOWN, math::Coordinate{ 3, 1 } },
		math::Coordinate{ 4, 1 })));
	ASSERT_TRUE(town->assign_bed(GIVER, bed_id));
	players.find(GIVER)->set_position({ TOWN, { 4, 1 } });

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 4, 1 }) });

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(giver_messages.try_pop(message));
	EXPECT_NE(dynamic_cast<const Protocol::Server::Message::SleepConfirm *>(
			  message.get()),
		  nullptr);
}

// El hitbox de la cama (footprint exportado por el editor) también acepta
// clics en sus otros tiles, no sólo en el tile de origen.
TEST_F(InteractionHandlersTest, SleepConfirmAcceptsClickOnBedFootprint)
{
	domain::world::Map *town = world.find_map(TOWN);
	ASSERT_NE(town, nullptr);
	const core::PlaceableId bed_id{ 100 };
	ASSERT_TRUE(town->add_placeable(std::make_unique<domain::decoration::Bed>(
		bed_id, core::ItemId{ "bed" },
		domain::world::MapPosition{ TOWN, math::Coordinate{ 3, 1 } },
		math::Coordinate{ 4, 1 })));
	ASSERT_TRUE(town->assign_bed(GIVER, bed_id));

	domain::world::MapElement bed_element;
	bed_element.type = domain::world::MapElementType::Bed;
	bed_element.position = math::Coordinate{ 3, 1 };
	bed_element.footprint = math::Coordinate{ 2, 2 };
	town->add_element(std::move(bed_element));

	players.find(GIVER)->set_position({ TOWN, { 5, 1 } });

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 4, 1 }) });

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(giver_messages.try_pop(message));
	EXPECT_NE(dynamic_cast<const Protocol::Server::Message::SleepConfirm *>(
			  message.get()),
		  nullptr);
}

// Comprueba que un clic sobre otro jugador envíe una oferta de regalo al destinatario.
TEST_F(InteractionHandlersTest, OffersGiftToNearbyPlayer)
{
	give_selected_apple();

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 2, 1 }) });

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(target_messages.try_pop(message));
	const auto *offer = dynamic_cast<const GiftOffer *>(message.get());
	ASSERT_NE(offer, nullptr);
	EXPECT_EQ(offer->get_sender(), "Giver");
	EXPECT_EQ(offer->get_offered_item(), "apple");
	EXPECT_FALSE(giver_messages.try_pop(message));
}

// Comprueba que aceptar una oferta transfiera el objeto al destinatario.
TEST_F(InteractionHandlersTest, AcceptingOfferTransfersTheItem)
{
	const auto offer_id = offer_gift();

	respond(offer_id, true);

	EXPECT_EQ(players.find(GIVER)->get_inventory().count(APPLE), 1U);
	EXPECT_EQ(players.find(TARGET)->get_inventory().count(APPLE), 1U);

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(giver_messages.try_pop(message));
	EXPECT_NE(dynamic_cast<const ChatUpdate *>(message.get()), nullptr);
	ASSERT_TRUE(target_messages.try_pop(message));
	EXPECT_NE(dynamic_cast<const ChatUpdate *>(message.get()), nullptr);
}

// Comprueba que rechazar una oferta conserve el objeto en el inventario del ofertante.
TEST_F(InteractionHandlersTest, RejectingOfferKeepsTheItem)
{
	const auto offer_id = offer_gift();

	respond(offer_id, false);

	EXPECT_EQ(players.find(GIVER)->get_inventory().count(APPLE), 2U);
	EXPECT_EQ(players.find(TARGET)->get_inventory().count(APPLE), 0U);

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(giver_messages.try_pop(message));
	const auto *chat = dynamic_cast<const ChatUpdate *>(message.get());
	ASSERT_NE(chat, nullptr);
	EXPECT_NE(chat->get_text().find("rejected"), std::string::npos);
}

// Comprueba que se ignoren mensajes sin carga útil de interacción y jugadores inexistentes.
TEST_F(InteractionHandlersTest, IgnoresUnusableRequests)
{
	EXPECT_NO_THROW(handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<Protocol::Client::Message::MessageBase>(
			Opcode::INTERACT) }));

	EXPECT_NO_THROW(handler.handle(ClientRequest{
		ClientRequest::Type::Message, core::PlayerId{ 99 }, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 2, 1 }) }));

	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(target_messages.try_pop(message));
}

// Comprueba que no se haga nada si el clic está lejos de todos los jugadores.
TEST_F(InteractionHandlersTest, IgnoresClicksAwayFromOtherPlayers)
{
	give_selected_apple();

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 5, 5 }) });

	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(target_messages.try_pop(message));
}

// El alcance al centro comunitario se mide desde cualquier tile de su
// hitbox, no desde el tile de origen (esquina superior izquierda).
TEST_F(InteractionHandlersTest, UsesCommunityCenterFromItsFarEdge)
{
	domain::world::Map *map = world.find_map(TOWN);
	ASSERT_NE(map, nullptr);
	map->add_element(domain::world::MapElement{
		.type = domain::world::MapElementType::CommunityCenter,
		.position = math::Coordinate{ 2, 2 },
		.footprint = math::Coordinate{ 3, 3 },
	});
	ASSERT_NE(players.find(GIVER), nullptr);
	players.find(GIVER)->set_position({ TOWN, { 5, 5 } });

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 2, 2 }) });

	std::shared_ptr<ServerMsg> message;
	EXPECT_TRUE(giver_messages.try_pop(message));
}

// El clic debe caer sobre el tile de la entidad, no sobre un tile vecino.
TEST_F(InteractionHandlersTest, IgnoresClicksNextToOtherPlayers)
{
	give_selected_apple();

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 2, 2 }) });

	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(target_messages.try_pop(message));
}

// Comprueba que ofrecer un regalo sin objeto seleccionado no envíe mensajes.
TEST_F(InteractionHandlersTest, IgnoresGiftWithoutSelectedItem)
{
	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 2, 1 }) });

	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(target_messages.try_pop(message));
}

// Comprueba que cancelar las ofertas avise al destinatario e invalide la respuesta.
TEST_F(InteractionHandlersTest, CancellingOffersNotifiesAndInvalidatesThem)
{
	const auto offer_id = offer_gift();

	interactions.cancel_offers_by(GIVER, monitor);

	std::shared_ptr<ServerMsg> message;
	ASSERT_TRUE(target_messages.try_pop(message));
	EXPECT_NE(dynamic_cast<const GiftCancelled *>(message.get()), nullptr);

	respond(offer_id, true);
	EXPECT_EQ(players.find(TARGET)->get_inventory().count(APPLE), 0U);
}

// Un clic sobre una vaca lista entrega sólo leche: ni los huevos de otras
// gallinas ni productos de animales que no estén en el tile clickeado.
TEST_F(InteractionHandlersTest, ClickingReadyCowCollectsOnlyMilk)
{
	world.add_map(tests::walkable_map(FARM, "Farm", 6, 6, MapType::Farm));

	std::vector<Item> animal_items{
		{ core::ItemId{ "cow" }, "Cow", ItemCategory::Animal, 1, false,
		  false },
		{ core::ItemId{ "chicken" }, "Chicken", ItemCategory::Animal, 1,
		  false, false },
		{ MILK, "Milk", ItemCategory::AnimalProduct, 50, true, true },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 50, true, true },
	};
	application::item::ItemRegistry animal_registry_items{ animal_items };
	GameConfig animal_config;
	const GameConfig::AnimalStats stats{ .max_per_farm = 2,
					     .production_days = 1,
					     .move_speed_tiles_per_second = 1.0,
					     .pause_min_seconds = 1.0,
					     .pause_max_seconds = 3.0 };
	animal_config.animals["cow"] = stats;
	animal_config.animals["chicken"] = stats;
	application::animal::AnimalRegistry animal_registry{
		{ domain::animal::AnimalDefinition{
			  .species = core::AnimalId{ "cow" },
			  .product_id = MILK,
			  .max_per_farm = 2,
			  .production_days = 1 },
		  domain::animal::AnimalDefinition{
			  .species = core::AnimalId{ "chicken" },
			  .product_id = EGG,
			  .accumulates_products = true,
			  .max_per_farm = 2,
			  .production_days = 1 } },
		animal_registry_items, animal_config
	};
	application::animal::AnimalService animals{
		players, world, animal_registry_items, animal_registry
	};
	ASSERT_EQ(animals.add(core::AnimalId{ "cow" }, 1).granted, 1U);
	ASSERT_EQ(animals.add(core::AnimalId{ "chicken" }, 1).granted, 1U);
	(void)animals.advance_day();
	(void)animals.advance_day();

	// Se ubican los animales en tiles distintos: la gallina queda fuera
	// del alcance del jugador para comprobar que no se la recolecta.
	auto &definitions =
		const_cast<std::vector<domain::animal::Animal> &>(animals.animals());
	ASSERT_EQ(definitions.size(), 2U);
	definitions[0].set_position({ FARM, { 3, 2 } });
	definitions[1].set_position({ FARM, { 5, 5 } });
	players.find(GIVER)->set_position({ FARM, { 2, 2 } });

	interactions.register_handlers(
		handler, InteractionServices{ .day_service = day,
					     .world = world,
					     .market = market,
					     .monitor = monitor,
					     .animals = &animals,
					     .community = &community,
					     .inventory = &inventory,
					     .config = config });

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 3, 2 }) });

	domain::player::Player *player = players.find(GIVER);
	ASSERT_NE(player, nullptr);
	EXPECT_EQ(player->get_inventory().count(MILK), 1U);
	EXPECT_EQ(player->get_inventory().count(EGG), 0U);
	EXPECT_EQ(definitions[0].pending_products(), 0U);
	EXPECT_EQ(definitions[1].pending_products(), 2U);

	// Un clic sobre un tile sin animal no entrega nada.
	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 1, 1 }) });
	EXPECT_EQ(player->get_inventory().count(MILK), 1U);
	EXPECT_EQ(player->get_inventory().count(EGG), 0U);
}

// El clic derecho sobre un cofre colocado abre su popup.
TEST_F(InteractionHandlersTest, InteractOpensTheChestPopup)
{
	world.add_map(tests::walkable_map(FARM, "Farm", 5, 5, MapType::Farm));
	domain::world::Map *farm = world.find_map(FARM);
	ASSERT_NE(farm, nullptr);

	const core::PlaceableId chest_id{ 42 };
	ASSERT_TRUE(farm->add_placeable(
		std::make_unique<domain::decoration::Chest>(
			chest_id,
			domain::world::MapPosition{ FARM,
						    math::Coordinate{ 1, 1 } })));
	players.find(GIVER)->set_position({ FARM, { 1, 1 } });

	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 1, 1 }) });

	ASSERT_TRUE(common_chests.open_chest(GIVER).has_value());
	EXPECT_EQ(*common_chests.open_chest(GIVER), chest_id);

	// Un segundo clic sobre el mismo cofre cierra el popup.
	handler.handle(ClientRequest{
		ClientRequest::Type::Message, GIVER, std::nullopt,
		std::make_shared<TileAction>(Opcode::INTERACT,
					     math::Coordinate{ 1, 1 }) });

	EXPECT_FALSE(common_chests.open_chest(GIVER).has_value());
}
