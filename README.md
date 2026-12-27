# Rainette

Cross roads and rivers, dodge trains and catch fireflies in this portrait
arcade game for Sailfish OS. Install Rainette from the Arcade carousel.
The game stays off the Sailfish home grid.

Use the stick to move or tap **SAUT** to jump forward. You can also tap
or swipe on the playfield. Aim for logs on the river and watch for flashing
lights before a train arrives. Each new row earns a point. Landing in the
middle of a new bank earns five extra points. You have three lives.

Tap the upper-right button to pause and tap the playfield to resume or
restart. The red × at the top left exits the game. Change the control size,
stick dead zone and button touch radius in Arcade and restart Rainette.
Keyboard controls use the arrow keys, Space and Escape.

## Build

- Run `make test` to check the game rules without a display.
- Run `make` with SDL2 and GLES2 development headers installed.
- Run `sfdk -c no-fix-version build` to create the Sailfish RPM.

## License

GPL version 3 or later. See [LICENSE](LICENSE).
