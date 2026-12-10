titania_add_app(app
    OUTPUT_NAME SereneThree
    DISPLAY_NAME "Serene Three"
    ICON resources/app.ico
    SOURCES main.cpp main_window.cpp main_window.hpp board_view.cpp board_view.hpp chimes.cpp chimes.hpp
)
target_link_libraries(app PRIVATE viewmodels winmm)
