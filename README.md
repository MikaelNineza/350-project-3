# CMPUT 350 HW 3

Background spritesheet obtained at: https://anokolisa.itch.io/action
Playable characters obtained at: https://craftpix.net/freebies/free-3-character-sprite-sheets-pixel-art/
sounds from: https://hiimspaceyyy.itch.io/cozy-retro-sfx?download

# Game Controls

Menu: 
| Screen | Key | Action |
|---|---|---|
| Menu | Enter | Start a match |
| Menu | Esc | Quit |
| Match | Esc | Pause |
| Pause | Esc | Resume |

Gameplay:
| Action | Player 1 | Player 2 |
|---|---|---|
| Move left / right | A / D | Left / Right arrows |
| Jump (press again in the air to double jump) | W | Up arrow |
| Fall faster | S | Down arrow |
| Attack | B | / |
| Block (hold, on the ground) | V | . |
| Dash (shared by both players) | C | haven't picked |

## AI Usage.
    Prompt #1: Take the spritesheet in Assets_City.png and remake sky.map where the background 
    is a blue sky and buildings. Also replace the current platform the player stands
    on in world.map with one of the platforms in Assets_City.png
    This updated the map files so that it fit more in the game we were going to make.

    Prompt #2: When a hit is landed, particles will be created at the point of contact and will fly away from the player who attacked (See TestHit in CombatSystem). I am trying to create the particles in createParticle. How do I randomize the direction?

    This gave me the code for ParticleSystem::createParticle() and the creation of the particles in CombatSystem::TestHit.

    Prompt #3: How to generalize the processing of key inputs throughout the execution of the entire game, given an ECS engine that contains multiple self contained scenes (provided with assignment spec).

    Gave two suggestions: a generalized system that scenes can register keys for with an action (a lambda passed in main.cpp) while using the InputComponent to keep track of keys pressed at a given frame, or a separate system for each scene where keys and their associated actions are defined in each system themselves. AI then provided the details for the generalized system route + syntax help (for KeySystem.h)

    Prompt #4: Given a vector of SpriteDraw elements, how can I sort them based on sComp.layer where the elements with a higher layer value should go first

    This gave me the lambda for stable_sort in SpriteSystem.h.

    Prompt #5: make a copy of sky.map in assets but replace every B with . in that copy and call that file buildings.map

    This was used so that I can separate the sky and the buildings to give them different parallax.
    
