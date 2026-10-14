target_sources(sv_common
	PRIVATE
        net/protocol_helpers.cpp
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp

	PUBLIC
        net/protocol_helpers.h
        liberror.h
        queue.h
        resolver.h
        resolvererror.h
        socket.h
        thread.h
)
