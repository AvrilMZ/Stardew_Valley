file(GLOB CPP_SRC
	"*.cpp"
)

target_sources(sv_tests
	PRIVATE ${CPP_SRC}
)

target_compile_definitions(sv_tests PRIVATE
	SV_TEST_CONFIG_FILE="${CMAKE_SOURCE_DIR}/server/config/game.toml"
)
