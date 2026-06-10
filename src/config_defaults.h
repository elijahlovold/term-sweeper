static const char* DEFAULT_CONFIG =
R"(# vim-sweeper config
[CLIENT/NC]

bg_color = 0xff00ff

line_number_left = true
line_number_right = false
line_number_top = true
line_number_bottom = false

[CLIENT/TARGET]

address = 127.0.0.1

[SERVER]

port = 31415

[SERVER/BOARD]

# defaults
grid_size = 20
n_mines = 40

max_reveal_recurse = 1000

[SERVER/PLAYER]

color = 0xcfcfcf
symbol_l = [
symbol_r = ]
)";
