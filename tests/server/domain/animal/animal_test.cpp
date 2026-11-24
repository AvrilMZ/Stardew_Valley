#include "server/domain/animal/animal.h"

#include <gtest/gtest.h>

#include <optional>
#include <stdexcept>

using domain::animal::Animal;
using domain::animal::AnimalDefinition;
using domain::animal::MilkYield;
using domain::world::MapPosition;

namespace
{
AnimalDefinition definition(const std::uint32_t production_days = 2,
			    const bool accumulates_products = false)
{
	return AnimalDefinition{ .species = core::AnimalId{ "chicken" },
				 .product_id = core::ItemId{ "egg" },
				 .accumulates_products = accumulates_products,
				 .max_per_farm = 4,
				 .production_days = production_days,
				 .move_speed_tiles_per_second = 1.0,
				 .pause_min_seconds = 0.5,
				 .pause_max_seconds = 1.5 };
}
} // namespace

// Comprueba que un animal sin posición inicial use una posición por defecto válida.
TEST(AnimalTest, StartsAtDefaultPositionWhenNoneIsGiven)
{
	const Animal animal{ definition() };

	EXPECT_EQ(animal.get_position(), MapPosition{});
	EXPECT_DOUBLE_EQ(animal.get_units().x, 0.0);
	EXPECT_DOUBLE_EQ(animal.get_units().y, 0.0);
}

// Comprueba que el animal conserve la posición inicial y exponga su definición.
TEST(AnimalTest, KeepsInitialPositionAndExposesDefinition)
{
	const MapPosition position{ core::MapId{ 7 }, { 3, 4 } };
	const auto spec = definition(3);
	const Animal animal{ spec, position };

	EXPECT_EQ(animal.get_position(), position);
	EXPECT_EQ(animal.get_species(), spec.species);
	EXPECT_EQ(animal.get_product_id(), spec.product_id);
	EXPECT_EQ(animal.get_definition().species, spec.species);
	EXPECT_EQ(animal.get_production_days(), 3U);
}

// Comprueba que los animales de interacción se vuelvan ordeñables y vuelvan a empezar al ordeñarlos.
TEST(AnimalTest, BecomesReadyAndResetsAfterMilking)
{
	Animal animal{ definition(2) };

	EXPECT_FALSE(animal.advance_day());
	EXPECT_EQ(animal.get_days_since_production(), 1U);
	EXPECT_EQ(animal.days_until_ready(), 1U);
	EXPECT_FALSE(animal.is_ready_to_milk());

	EXPECT_TRUE(animal.advance_day());
	EXPECT_EQ(animal.days_until_ready(), 0U);
	EXPECT_TRUE(animal.is_ready_to_milk());
	EXPECT_FALSE(animal.advance_day());

	const MilkYield yield = animal.milk(10);
	ASSERT_EQ(yield.product_id, core::ItemId{ "egg" });
	EXPECT_EQ(yield.quantity, 1U);
	EXPECT_FALSE(animal.is_ready_to_milk());
	EXPECT_EQ(animal.get_days_since_production(), 0U);
	EXPECT_EQ(animal.milk(10).quantity, 0U);
}

// Comprueba que un animal de interacción que acumula siga poniendo huevos
// aunque nadie los recolecte, y que la recolección retire todos a la vez.
TEST(AnimalTest, AccumulatesProductsWhileWaitingForInteraction)
{
	Animal animal{ definition(1, true) };

	EXPECT_TRUE(animal.accumulates_products());
	EXPECT_FALSE(animal.is_ready_to_milk());
	EXPECT_TRUE(animal.advance_day());
	EXPECT_TRUE(animal.advance_day());
	EXPECT_TRUE(animal.advance_day());

	EXPECT_EQ(animal.pending_products(), 3U);
	EXPECT_TRUE(animal.is_ready_to_milk());

	const MilkYield yield = animal.milk(10);
	EXPECT_EQ(yield.product_id, core::ItemId{ "egg" });
	EXPECT_EQ(yield.quantity, 3U);
	EXPECT_EQ(animal.pending_products(), 0U);
	EXPECT_FALSE(animal.is_ready_to_milk());
}

// Comprueba que las vacas (sin acumulación) esperen con un solo producto.
TEST(AnimalTest, DoesNotAccumulateProductsForNonAccumulatingAnimals)
{
	Animal animal{ definition(1) };

	EXPECT_TRUE(animal.advance_day());
	EXPECT_FALSE(animal.advance_day());
	EXPECT_FALSE(animal.advance_day());

	EXPECT_EQ(animal.pending_products(), 1U);
	EXPECT_TRUE(animal.is_ready_to_milk());
	EXPECT_EQ(animal.milk(10).quantity, 1U);
}

// Comprueba que una recolección parcial deje el resto pendiente.
TEST(AnimalTest, MilkRespectsRequestedQuantityAndKeepsRemainder)
{
	Animal animal{ definition(1, true) };

	ASSERT_TRUE(animal.advance_day());
	ASSERT_TRUE(animal.advance_day());
	ASSERT_TRUE(animal.advance_day());

	EXPECT_EQ(animal.milk(2).quantity, 2U);
	EXPECT_EQ(animal.pending_products(), 1U);
	EXPECT_TRUE(animal.is_ready_to_milk());
	EXPECT_EQ(animal.milk(2).quantity, 1U);
	EXPECT_FALSE(animal.is_ready_to_milk());
}

// Comprueba que los productos acumulados se retiren hasta donde se solicite.
TEST(AnimalTest, AccumulatesProductsUntilCollected)
{
	Animal animal{ definition(2, true) };

	EXPECT_FALSE(animal.is_ready_to_milk());
	EXPECT_EQ(animal.milk(10).quantity, 0U);
	EXPECT_FALSE(animal.advance_day());
	EXPECT_TRUE(animal.advance_day());
	EXPECT_EQ(animal.pending_products(), 1U);
	EXPECT_EQ(animal.get_days_since_production(), 0U);

	EXPECT_EQ(animal.take_pending_products(5), 1U);
	EXPECT_EQ(animal.take_pending_products(5), 0U);
	EXPECT_EQ(animal.pending_products(), 0U);
}

// Comprueba que se rechacen definiciones con un ciclo productivo de cero días.
TEST(AnimalTest, RejectsZeroProductionDays)
{
	EXPECT_THROW(Animal(definition(0)), std::invalid_argument);
}

// Comprueba que los parámetros de divague se puedan leer y modificar.
TEST(AnimalTest, ReadsAndWritesWanderState)
{
	Animal animal{ definition() };

	EXPECT_DOUBLE_EQ(animal.get_move_accumulator(), 0.0);
	EXPECT_DOUBLE_EQ(animal.get_pause_remaining(), 0.0);
	animal.set_move_accumulator(1.25);
	animal.set_pause_remaining(0.75);
	EXPECT_DOUBLE_EQ(animal.get_move_accumulator(), 1.25);
	EXPECT_DOUBLE_EQ(animal.get_pause_remaining(), 0.75);
}
