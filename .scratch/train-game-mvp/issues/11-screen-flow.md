Type: grilling
Status: open
Label: wayfinder:grilling

# Screen flow

## Question

What screens does the MVP have and how does the player move between them? Settle: the menu's look and layout (ImGui window or custom, title text, Start/Quit buttons, keyboard navigation with Return/arrows), what Start does (load the GameMap; on failure the error modal from [Layout file format](05-layout-file-format.md) over the menu, closeable only), whether the game screen keeps or discards its state on Esc (does Start after Esc reload the file and restart the train?), whether Esc on the menu quits or does nothing, window close (title-bar ×, Cmd+Q on macOS) from any screen, and what the state dump's `screen` field reports for each (see [Agent verification environment](07-agent-verification-environment.md)).
