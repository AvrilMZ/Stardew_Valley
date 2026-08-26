target_sources(sv_common
	PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp

	PUBLIC
        liberror.h
        queue.h
        resolver.h
        resolvererror.h
        socket.h
        thread.h
)
