file(GLOB CPP_SRC
	"*.cpp"
)

target_sources(sv_tests
	PRIVATE ${CPP_SRC}
)
