#include "server/application/gift/gift_service.h"

#include <gtest/gtest.h>

using application::gift::GiftService;

namespace
{
const core::PlayerId GIVER{ 1 };
const core::PlayerId TARGET{ 2 };
const core::ItemId APPLE{ "apple" };
} // namespace

// Comprueba que las ofertas se crean con identificadores únicos y se pueden consultar.
TEST(GiftServiceTest, CreatesAndReadsOffers)
{
	GiftService service;

	const auto first = service.create_offer(GIVER, TARGET, 3, APPLE);
	const auto second = service.create_offer(TARGET, GIVER, 1, APPLE);

	EXPECT_NE(first, second);

	const auto offer = service.get_offer(first);
	ASSERT_TRUE(offer.has_value());
	EXPECT_EQ(offer->id, first);
	EXPECT_EQ(offer->giver, GIVER);
	EXPECT_EQ(offer->target, TARGET);
	EXPECT_EQ(offer->slot, 3U);
	EXPECT_EQ(offer->item, APPLE);
}

// Comprueba que get_offer no consume la oferta pero take_offer sí la elimina.
TEST(GiftServiceTest, TakeOfferConsumesItWhileGetOfferDoesNot)
{
	GiftService service;
	const auto id = service.create_offer(GIVER, TARGET, 0, APPLE);

	EXPECT_TRUE(service.get_offer(id).has_value());
	EXPECT_TRUE(service.get_offer(id).has_value());

	const auto taken = service.take_offer(id);
	ASSERT_TRUE(taken.has_value());
	EXPECT_EQ(taken->id, id);
	EXPECT_FALSE(service.get_offer(id).has_value());
}

// Comprueba que buscar o tomar una oferta inexistente devuelve std::nullopt.
TEST(GiftServiceTest, UnknownOfferReturnsNullopt)
{
	GiftService service;

	EXPECT_FALSE(service.get_offer(core::GiftId{ 99 }).has_value());
	EXPECT_FALSE(service.take_offer(core::GiftId{ 99 }).has_value());
}

// Comprueba que cancelar siendo el ofertante avisa a los destinatarios y borra sus ofertas.
TEST(GiftServiceTest, CancelAsGiverNotifiesTargetsAndRemovesOffers)
{
	GiftService service;
	const core::PlayerId other{ 3 };
	const auto first = service.create_offer(GIVER, TARGET, 0, APPLE);
	const auto second = service.create_offer(GIVER, other, 1, APPLE);
	const auto unrelated = service.create_offer(TARGET, other, 2, APPLE);

	const auto notified = service.cancel_by_player(GIVER);

	EXPECT_EQ(notified.size(), 2U);
	EXPECT_FALSE(service.get_offer(first).has_value());
	EXPECT_FALSE(service.get_offer(second).has_value());
	EXPECT_TRUE(service.get_offer(unrelated).has_value());
}

// Comprueba que cancelar siendo el destinatario borra la oferta sin avisar a nadie.
TEST(GiftServiceTest, CancelAsTargetRemovesOffersWithoutNotifying)
{
	GiftService service;
	const auto id = service.create_offer(GIVER, TARGET, 0, APPLE);

	const auto notified = service.cancel_by_player(TARGET);

	EXPECT_TRUE(notified.empty());
	EXPECT_FALSE(service.get_offer(id).has_value());
}
