#include "server/domain/market/vendor.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using domain::market::CatalogRotation;
using domain::market::Vendor;

namespace
{
std::vector<core::ItemId> make_items(const int count)
{
	std::vector<core::ItemId> items;
	items.reserve(static_cast<std::size_t>(count));
	for (int index = 0; index < count; ++index) {
		items.emplace_back("item_" + std::to_string(index));
	}
	return items;
}
} // namespace

// Comprueba que un vendedor sin rotación ofrezca siempre todo su catálogo.
TEST(VendorTest, WithoutRotationReturnsTheWholeCatalog)
{
	Vendor vendor;
	vendor.sells = make_items(10);

	const std::vector<core::ItemId> stock = vendor.stock_for(3, 7);

	ASSERT_EQ(stock.size(), vendor.sells.size());
	for (std::size_t index = 0; index < stock.size(); ++index) {
		EXPECT_EQ(stock[index], vendor.sells[index]);
	}
}

// Comprueba que la rotación diaria avance en bloques del tamaño configurado.
TEST(VendorTest, DailyRotationAdvancesInBlocks)
{
	Vendor vendor;
	vendor.catalog_rotation = CatalogRotation::Daily;
	vendor.sells = make_items(15);

	const std::vector<core::ItemId> day_one = vendor.stock_for(1, 7);
	const std::vector<core::ItemId> day_two = vendor.stock_for(2, 7);
	const std::vector<core::ItemId> day_three = vendor.stock_for(3, 7);

	ASSERT_EQ(day_one.size(), 7U);
	EXPECT_EQ(day_one.front().value(), "item_0");
	EXPECT_EQ(day_one.back().value(), "item_6");

	ASSERT_EQ(day_two.size(), 7U);
	EXPECT_EQ(day_two.front().value(), "item_7");
	EXPECT_EQ(day_two.back().value(), "item_13");

	// El tercer bloque no entra completo: se completa con el comienzo
	// del catálogo.
	ASSERT_EQ(day_three.size(), 7U);
	EXPECT_EQ(day_three[0].value(), "item_14");
	EXPECT_EQ(day_three[1].value(), "item_0");
	EXPECT_EQ(day_three.back().value(), "item_5");
}

// Comprueba que el catálogo vuelva al primer bloque después de recorrer
// todos los productos.
TEST(VendorTest, DailyRotationWrapsAround)
{
	Vendor vendor;
	vendor.catalog_rotation = CatalogRotation::Daily;
	vendor.sells = make_items(7);

	const std::vector<core::ItemId> first_day = vendor.stock_for(1, 7);
	const std::vector<core::ItemId> second_day = vendor.stock_for(2, 7);

	ASSERT_EQ(first_day.size(), 7U);
	ASSERT_EQ(second_day.size(), 7U);
	for (std::size_t index = 0; index < first_day.size(); ++index) {
		EXPECT_EQ(first_day[index], second_day[index]);
	}
}

// Comprueba que un catálogo más chico que el bloque diario se muestre
// completo.
TEST(VendorTest, DailyRotationKeepsSmallCatalogsComplete)
{
	Vendor vendor;
	vendor.catalog_rotation = CatalogRotation::Daily;
	vendor.sells = make_items(3);

	const std::vector<core::ItemId> stock = vendor.stock_for(5, 7);

	ASSERT_EQ(stock.size(), 3U);
	EXPECT_EQ(stock[0].value(), "item_0");
	EXPECT_EQ(stock[1].value(), "item_1");
	EXPECT_EQ(stock[2].value(), "item_2");
}

// Comprueba las consultas de compra y venta del vendedor.
TEST(VendorTest, ReportsWhichItemsItBuysAndSells)
{
	Vendor vendor;
	vendor.buys = make_items(2);
	vendor.sells = make_items(3);

	EXPECT_TRUE(vendor.buys_item(core::ItemId{ "item_1" }));
	EXPECT_FALSE(vendor.buys_item(core::ItemId{ "item_2" }));
	EXPECT_TRUE(vendor.sells_item(core::ItemId{ "item_2" }));
	EXPECT_FALSE(vendor.sells_item(core::ItemId{ "other" }));
}
