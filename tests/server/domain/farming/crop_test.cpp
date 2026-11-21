#include "server/domain/farming/crop.h"
#include "server/domain/farming/quality_utils.h"

#include <gtest/gtest.h>

#include <string>
#include <unordered_map>
#include <utility>

#include "common/quality.h"
#include "server/infrastructure/config/config_loader.h"

using domain::farming::Crop;
using domain::farming::HarvestResult;
using Quality = ::Quality;

namespace
{
domain::farming::CropDefinition make_crop(std::string id, const std::int32_t growth_days,
			       const std::int32_t waterings_per_day,
			       const std::int32_t regrow_days = 0,
			       const std::int32_t regrow_yield = 0,
			       const bool tolerates_skipped_watering = false)
{
	domain::farming::CropDefinition crop;
	crop.id = std::move(id);
	crop.seed_id = core::ItemId{ crop.id + "_seed" };
	crop.product_id = core::ItemId{ crop.id };
	crop.growth_days = growth_days;
	crop.waterings_per_day = waterings_per_day;
	crop.regrow_days = regrow_days;
	crop.regrow_yield = regrow_yield;
	crop.tolerates_skipped_watering = tolerates_skipped_watering;
	return crop;
}

domain::farming::CropDefinition strawberry()
{
	return make_crop("strawberry", 4, 2, 2, 1);
}

domain::farming::CropDefinition green_onion()
{
	return make_crop("green_onion", 2, 3);
}

domain::farming::CropDefinition potato()
{
	return make_crop("potato", 3, 2, 0, 0, true);
}

domain::farming::CropDefinition pumpkin()
{
	return make_crop("pumpkin", 7, 1);
}

void water_times(Crop &crop, const std::int32_t times)
{
	for (std::int32_t i = 0; i < times; ++i) {
		EXPECT_TRUE(crop.water());
	}
}

void grow_one_day(Crop &crop)
{
	water_times(crop, crop.get_waterings_per_day());
	crop.advance_day();
}
} // namespace

// Comprueba el crecimiento de la frutilla y que vuelva a producir tras dos días de rebrote.
TEST(CropTest, StrawberryIsReadyAfterFourWateredDaysAndRegrowsEveryTwoDays)
{
	Crop crop{ strawberry() };

	EXPECT_FALSE(crop.is_ready());
	EXPECT_EQ(crop.stage(), 0);
	EXPECT_TRUE(crop.needs_water());

	for (std::int32_t day = 1; day <= 4; ++day) {
		SCOPED_TRACE(day);
		water_times(crop, 2);
		EXPECT_TRUE(crop.is_watered_today());
		EXPECT_FALSE(crop.water());
		crop.advance_day();

		EXPECT_EQ(crop.get_growth_days_done(), day);
		EXPECT_EQ(crop.get_waterings_today(), 0);
		if (day < 4) {
			EXPECT_FALSE(crop.is_ready());
			EXPECT_TRUE(crop.needs_water());
		}
	}

	EXPECT_TRUE(crop.is_ready());
	EXPECT_EQ(crop.stage(), 4);
	EXPECT_FALSE(crop.needs_water());
	EXPECT_EQ(crop.get_cycle_days(), 4);
	EXPECT_EQ(crop.get_watered_days(), 4);

	const std::optional<HarvestResult> first = crop.harvest(1.0);
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ(first->product_id.value(), "strawberry");
	EXPECT_EQ(first->quantity, 1);
	EXPECT_EQ(first->quality, Quality::PERFECT);
	EXPECT_TRUE(first->regenerates);
	EXPECT_TRUE(crop.is_regrowing());
	EXPECT_FALSE(crop.is_ready());
	EXPECT_EQ(crop.get_growth_days_required(), 2);
	EXPECT_TRUE(crop.needs_water());

	for (std::int32_t day = 1; day <= 2; ++day) {
		SCOPED_TRACE(day);
		grow_one_day(crop);
	}

	EXPECT_TRUE(crop.is_ready());
	const std::optional<HarvestResult> second = crop.harvest(1.0);
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ(second->quantity, 1);
	EXPECT_EQ(second->quality, Quality::PERFECT);
	EXPECT_TRUE(second->regenerates);
}

// Comprueba que la cebolla de verdeo requiera tres riegos diarios y desaparezca al cosecharse.
TEST(CropTest, GreenOnionRequiresThreeWateringsAndDoesNotRegrow)
{
	Crop crop{ green_onion() };

	water_times(crop, 2);
	crop.advance_day();
	EXPECT_EQ(crop.get_growth_days_done(), 0);
	EXPECT_FALSE(crop.is_ready());

	for (std::int32_t day = 0; day < 2; ++day) {
		grow_one_day(crop);
	}

	EXPECT_TRUE(crop.is_ready());
	const std::optional<HarvestResult> harvest = crop.harvest(1.0);
	ASSERT_TRUE(harvest.has_value());
	EXPECT_FALSE(harvest->regenerates);
	EXPECT_TRUE(crop.was_harvested());
	EXPECT_FALSE(crop.can_harvest());
	EXPECT_FALSE(crop.is_regrowing());
}

// Comprueba que el crecimiento parcial avance con riego y se detenga si no recibe agua.
TEST(CropTest, PotatoGrowsWithPartialWateringButNotWithoutWater)
{
	Crop crop{ potato() };

	crop.advance_day();
	EXPECT_EQ(crop.get_growth_days_done(), 0);

	water_times(crop, 1);
	crop.advance_day();
	EXPECT_EQ(crop.get_growth_days_done(), 1);
	EXPECT_EQ(crop.get_watered_days(), 0);
	EXPECT_EQ(crop.get_waterings_today(), 0);

	water_times(crop, 2);
	crop.advance_day();
	EXPECT_EQ(crop.get_growth_days_done(), 2);
	EXPECT_EQ(crop.get_watered_days(), 1);

	water_times(crop, 1);
	crop.advance_day();
	EXPECT_TRUE(crop.is_ready());
	EXPECT_EQ(crop.get_cycle_days(), 4);

	const std::optional<HarvestResult> harvest = crop.harvest(0.0);
	ASSERT_TRUE(harvest.has_value());
	EXPECT_EQ(harvest->quality, Quality::BASE);
}

// Comprueba que la calabaza alcance la madurez después de siete días regados.
TEST(CropTest, PumpkinTakesSevenWateredDays)
{
	Crop crop{ pumpkin() };

	for (std::int32_t day = 1; day <= 7; ++day) {
		SCOPED_TRACE(day);
		grow_one_day(crop);
		if (day < 7) {
			EXPECT_FALSE(crop.is_ready());
		}
	}

	EXPECT_TRUE(crop.is_ready());
	EXPECT_EQ(crop.get_cycle_days(), 7);
	EXPECT_EQ(crop.get_watered_days(), 7);
}

// Comprueba que cosechar tarde o saltarse riegos reduzca la calidad obtenida.
TEST(CropTest, LateHarvestAndSkippedWateringLowerQuality)
{
	Crop perfect{ pumpkin() };
	for (int day = 0; day < 7; ++day) {
		grow_one_day(perfect);
	}
	const std::optional<HarvestResult> perfect_harvest =
		perfect.preview_harvest(1.0);
	ASSERT_TRUE(perfect_harvest.has_value());
	EXPECT_EQ(perfect_harvest->quality, Quality::PERFECT);

	Crop late{ make_crop("late", 1, 1) };
	grow_one_day(late);
	ASSERT_TRUE(late.is_ready());
	const std::optional<HarvestResult> immediate =
		late.preview_harvest(0.0);
	ASSERT_TRUE(immediate.has_value());
	EXPECT_EQ(immediate->quality, Quality::EXCELLENT);

	late.advance_day();
	late.advance_day();
	late.advance_day();
	const std::optional<HarvestResult> delayed = late.preview_harvest(0.0);
	ASSERT_TRUE(delayed.has_value());
	EXPECT_EQ(delayed->quality, Quality::GOOD);

	Crop unwatered{ make_crop("unwatered", 2, 2) };
	for (int i = 0; i < 3; ++i) {
		unwatered.advance_day();
	}
	grow_one_day(unwatered);
	grow_one_day(unwatered);
	ASSERT_TRUE(unwatered.is_ready());
	const std::optional<HarvestResult> poor =
		unwatered.preview_harvest(0.0);
	ASSERT_TRUE(poor.has_value());
	EXPECT_EQ(poor->quality, Quality::BASE);
}

// Comprueba que el contador de riegos se reinicie por día y no se exija al cultivo maduro.
TEST(CropTest, WateringResetsEachDayAndReadyCropsDoNotNeedWater)
{
	Crop crop{ make_crop("one_day", 1, 1) };

	EXPECT_TRUE(crop.water());
	EXPECT_FALSE(crop.water());
	EXPECT_FALSE(crop.needs_water());

	crop.advance_day();
	EXPECT_TRUE(crop.is_ready());
	EXPECT_FALSE(crop.needs_water());
	EXPECT_FALSE(crop.water());
}

// Comprueba que cada intervalo de suerte se traduzca al nivel de calidad esperado.
TEST(QualityTest, MapsScoresToTheFiveQualityLevels)
{
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.0),
		  Quality::BASE);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.44),
		  Quality::BASE);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.45),
		  Quality::GOOD);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.60),
		  Quality::EXCELLENT);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.78),
		  Quality::AMAZING);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(0.92),
		  Quality::PERFECT);
	EXPECT_EQ(domain::farming::QualityUtils::quality_from_score(1.0),
		  Quality::PERFECT);

	EXPECT_EQ(domain::farming::QualityUtils::quality_key(Quality::BASE),
		  "base");
	EXPECT_EQ(domain::farming::QualityUtils::quality_key(Quality::GOOD),
		  "good");
	EXPECT_EQ(
		domain::farming::QualityUtils::quality_key(Quality::EXCELLENT),
		"excellent");
	EXPECT_EQ(domain::farming::QualityUtils::quality_key(Quality::AMAZING),
		  "amazing");
	EXPECT_EQ(domain::farming::QualityUtils::quality_key(Quality::PERFECT),
		  "perfect");
}

// Comprueba que el precio use los multiplicadores de calidad provistos por la configuración.
TEST(QualityTest, MultipliersComeFromTheGameConfiguration)
{
	infrastructure::config::TomlConfigLoader loader;
	const domain::config::GameConfig config =
		loader.load(SV_TEST_CONFIG_FILE);

	EXPECT_DOUBLE_EQ(domain::farming::QualityUtils::quality_multiplier(
				 Quality::BASE, config.quality_multipliers),
			 1.0);
	EXPECT_DOUBLE_EQ(domain::farming::QualityUtils::quality_multiplier(
				 Quality::GOOD, config.quality_multipliers),
			 1.25);
	EXPECT_DOUBLE_EQ(domain::farming::QualityUtils::quality_multiplier(
				 Quality::EXCELLENT,
				 config.quality_multipliers),
			 2.0);
	EXPECT_DOUBLE_EQ(domain::farming::QualityUtils::quality_multiplier(
				 Quality::AMAZING, config.quality_multipliers),
			 4.0);
	EXPECT_DOUBLE_EQ(domain::farming::QualityUtils::quality_multiplier(
				 Quality::PERFECT, config.quality_multipliers),
			 8.0);
}

// Comprueba que el multiplicador de calidad se aplique al precio base del producto.
TEST(QualityTest, AppliesQualityMultiplierToTheBasePrice)
{
	const std::unordered_map<std::string, double> multipliers{
		{ "base", 1.0 },    { "good", 1.25 },	{ "excellent", 2.0 },
		{ "amazing", 4.0 }, { "perfect", 8.0 },
	};

	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  12, Quality::BASE, multipliers),
		  12);
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  12, Quality::GOOD, multipliers),
		  15);
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  12, Quality::EXCELLENT, multipliers),
		  24);
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  12, Quality::AMAZING, multipliers),
		  48);
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  12, Quality::PERFECT, multipliers),
		  96);

	// Sin configuración se usan los multiplicadores por defecto.
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  10, Quality::PERFECT, {}),
		  80);
	EXPECT_EQ(domain::farming::QualityUtils::adjusted_price(
			  0, Quality::PERFECT, multipliers),
		  0);
}

// Comprueba que un cultivo inmaduro no produzca una cosecha.
TEST(CropTest, CannotHarvestBeforeReachingMaturity)
{
	Crop crop{ strawberry() };

	EXPECT_FALSE(crop.can_harvest());
	EXPECT_FALSE(crop.preview_harvest(1.0).has_value());
	EXPECT_FALSE(crop.harvest(1.0).has_value());
	EXPECT_FALSE(crop.was_harvested());
}
