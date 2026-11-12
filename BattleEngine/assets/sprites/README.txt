CHARACTER SPRITES
=================

Added from the supplied character sprite sheet. Each character has five transparent PNG sprites:

  *_front.png  - front-facing battle sprite
  *_back.png   - back-facing battle sprite
  *_left.png   - left-facing sprite
  *_right.png  - right-facing sprite
  *_attack.png - attack/action sprite

Characters:
  samurai, archer, healer, psychic

The existing SFML BattleRenderer already loads *_front.png for enemies and *_back.png for the player, so those two views are used automatically by the game. The left/right/attack assets are included for future movement/attack animation integration.

The original supplied sheet is preserved as:
  character_sprite_sheet.png
