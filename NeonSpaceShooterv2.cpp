#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <optional>
#include <string>
#include <fstream>
#include <random>
#include <filesystem>
#include <algorithm>

// --- AYARLAR ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PLAYER_SPEED = 400.f;
const float BULLET_SPEED = 700.f;
const float ENEMY_SPEED = 200.f;
const float FIRE_COOLDOWN = 0.15f;
const int INITIAL_LIVES = 3;

enum class GameState { MENU, PLAYING, PAUSED, GAMEOVER, SETTINGS };

// --- RESOURCES ---
struct ResourceManager {
    sf::Font font;
    sf::SoundBuffer shootBuf, explodeBuf, powerBuf;
    sf::Music bgm;
    float masterVolume = 50.f;
    bool loadAll() {
        bool ok = true;
    if (!font.openFromFile("arial.ttf")) {
            if (!font.openFromFile("/System/Library/Fonts/Supplemental/Arial.ttf")) {
                if (!font.openFromFile("/System/Library/Fonts/Helvetica.ttc")) {
                    std::cerr << "HATA: Font bulunamadi" << std::endl;
                    ok = false;
                }
            }
        }
        if (!shootBuf.loadFromFile("shoot.wav")) {/*silent fallback*/}
        if (!explodeBuf.loadFromFile("explode.wav")) {/*silent fallback*/}
        if (!powerBuf.loadFromFile("power.wav")) {/*silent fallback*/}
        if (!bgm.openFromFile("bgm.ogg")) {/*silent fallback*/} else { bgm.setLooping(true); bgm.setVolume(masterVolume); }
        return ok;
    }
};

// --- Nesneler ---
struct Particle {
    sf::RectangleShape shape;
    sf::Vector2f velocity;
    float lifetime;
    bool active = false;
};

struct Bullet {
    sf::RectangleShape shape;
    bool active = false;
};

enum class EnemyType { BASIC, ZIGZAG, SHOOTER, BOSS };
struct Enemy {
    sf::RectangleShape shape;
    EnemyType type = EnemyType::BASIC;
    float rotationSpeed = 0.f;
    float hp = 1.f;
    float timer = 0.f; // for zigzag or shooting
};

enum class PowerType { NONE, TRIPLE, RAPID, SHIELD, HEALTH };
struct PowerUp {
    sf::CircleShape shape;
    PowerType type = PowerType::NONE;
    float lifetime = 6.f;
    bool active = false;
};

// --- Helper functions ---
static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
static int randint(int a, int b) { std::uniform_int_distribution<int> d(a, b); return d(rng); }
static float randf(float a, float b) { std::uniform_real_distribution<float> d(a, b); return d(rng); }

// --- Highscore ---
int loadHighscore() {
    std::ifstream f("highscore.txt");
    int h = 0; if (f) f >> h; return h;
}
void saveHighscore(int s) {
    int h = loadHighscore(); if (s > h) { std::ofstream f("highscore.txt"); if (f) f << s; }
}

// --- Oyun ---
int main() {
    ResourceManager res; res.loadAll();

    sf::ContextSettings settings; settings.antiAliasingLevel = 8;
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Neon Space Shooter v2", sf::State::Windowed, settings);
    window.setFramerateLimit(60);

    // UI text
    sf::Text titleText(res.font); titleText.setString("NEON SPACE"); titleText.setCharacterSize(48); titleText.setFillColor(sf::Color::Cyan);
    sf::Text menuText(res.font); menuText.setCharacterSize(20); menuText.setFillColor(sf::Color::White);
    sf::Text scoreText(res.font); scoreText.setCharacterSize(20); scoreText.setFillColor(sf::Color::White);
    sf::Text livesText(res.font); livesText.setCharacterSize(20); livesText.setFillColor(sf::Color::White);
    sf::Text infoText(res.font); infoText.setCharacterSize(18); infoText.setFillColor(sf::Color::White);

    // Player
    sf::ConvexShape player; player.setPointCount(10);
    player.setPoint(0, {-10.f, -25.f}); player.setPoint(9, {10.f, -25.f});
    player.setPoint(1, {-10.f, -15.f}); player.setPoint(8, {10.f, -15.f});
    player.setPoint(2, {-25.f, 10.f}); player.setPoint(7, {25.f, 10.f});
    player.setPoint(3, {-10.f, 10.f}); player.setPoint(6, {10.f, 10.f});
    player.setPoint(4, {-10.f, 20.f}); player.setPoint(5, {10.f, 20.f});
    player.setFillColor(sf::Color::Black); player.setOutlineThickness(2); player.setOutlineColor(sf::Color::White);
    player.setPosition({WINDOW_WIDTH/2.f, WINDOW_HEIGHT - 50.f});

    // Parallax star layers
    struct Layer { std::vector<sf::CircleShape> stars; float speed; };
    std::vector<Layer> layers;
    for (int L=0; L<3; ++L) {
        Layer ly; ly.speed = 40.f + 40.f * L;
        for (int i=0;i<40;i++){ sf::CircleShape s(randint(1,2)); s.setPosition({randf(0, WINDOW_WIDTH), randf(0, WINDOW_HEIGHT)}); s.setFillColor(sf::Color(255,255,255,120 - L*30)); ly.stars.push_back(s); }
        layers.push_back(ly);
    }

    // Pools
    std::vector<Bullet> bullets(200);
    for (auto &b: bullets) { b.shape.setSize({4.f, 12.f}); b.shape.setFillColor(sf::Color::Yellow); b.active=false; }
    std::vector<Particle> particles(200);
    for (auto &p: particles) { p.shape.setSize({4.f,4.f}); p.active=false; }
    std::vector<Enemy> enemies;
    std::vector<PowerUp> powerups(10);
    for (auto &pu: powerups){ pu.shape.setRadius(8.f); pu.active=false; }

    sf::Clock clock; float fireTimer = 0.f; float spawnTimer = 0.f; int score = 0; int lives = INITIAL_LIVES; int highscore = loadHighscore();
    GameState state = GameState::MENU; bool running=true; bool rapidFire=false; float rapidTimer=0.f; bool shield=false; float shieldTimer=0.f; bool triple=false; float tripleTimer=0.f;

    // Sounds
    sf::Sound shootSound(res.shootBuf), explodeSound(res.explodeBuf), powerSound(res.powerBuf);
    if (res.bgm.getStatus()!=sf::Music::Status::Playing) { res.bgm.setVolume(res.masterVolume); res.bgm.play(); }

    while (window.isOpen() && running) {
        float dt = clock.restart().asSeconds();
        // Events
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                if (keyEvent->code==sf::Keyboard::Key::Escape) {
                    if (state==GameState::PLAYING) state=GameState::PAUSED; else if (state==GameState::PAUSED) state=GameState::PLAYING;
                }
                if (state==GameState::GAMEOVER && keyEvent->code==sf::Keyboard::Key::R) {
                    state = GameState::PLAYING; score=0; lives=INITIAL_LIVES; enemies.clear(); for (auto &p: bullets) p.active=false; for (auto &p: particles) p.active=false; player.setPosition({WINDOW_WIDTH/2.f, WINDOW_HEIGHT-50.f});
                }
                if (state==GameState::MENU && keyEvent->code==sf::Keyboard::Key::Enter) { state=GameState::PLAYING; score=0; lives=INITIAL_LIVES; enemies.clear(); }
            }
        }

        if (state==GameState::PLAYING) {
            // Input
            sf::Vector2f mv(0.f,0.f);
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) mv.x -= PLAYER_SPEED;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) mv.x += PLAYER_SPEED;
            player.move(mv*dt);
            sf::Vector2f pos = player.getPosition(); pos.x = std::clamp(pos.x, 20.f, (float)WINDOW_WIDTH-20.f); player.setPosition(pos);

            // Firing
            fireTimer += dt; if (rapidFire) fireTimer += dt*3.f; // faster if rapid
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && fireTimer>= (rapidFire?FIRE_COOLDOWN*0.35f:FIRE_COOLDOWN)) {
                fireTimer = 0.f; // spawn bullet(s)
                // find inactive bullets in pool
                if (triple) {
                    int spawned=0;
                    for (auto &b: bullets) if (!b.active && spawned<3) { b.active=true; b.shape.setPosition(player.getPosition()); b.shape.setRotation(spawned==1?sf::degrees(0.f):(spawned==0?sf::degrees(-10.f):sf::degrees(10.f))); spawned++; }
                } else {
                    for (auto &b: bullets) if (!b.active) { b.active=true; b.shape.setPosition(player.getPosition()); break; }
                }
                if (res.shootBuf.getSampleCount()>0) shootSound.play();
            }

            // Bullets update
            for (auto &b: bullets) if (b.active) {
                float rad = b.shape.getRotation().asRadians(); b.shape.move({std::sin(rad)*200.f*dt, -BULLET_SPEED*dt});
                if (b.shape.getPosition().y < -10 || b.shape.getPosition().x<-50 || b.shape.getPosition().x>WINDOW_WIDTH+50) b.active=false;
            }

            // Spawn enemies
            spawnTimer += dt; if (spawnTimer>0.6f) { spawnTimer=0.f; Enemy e; int t = randint(0, 100);
                if (score>400 && randint(0,100) < 10) { // boss
                    e.type = EnemyType::BOSS; e.shape.setSize({80.f,80.f}); e.hp = 20; e.shape.setFillColor(sf::Color(200,50,200)); e.shape.setOrigin({40.f,40.f}); e.shape.setPosition({randf(100, WINDOW_WIDTH-100), -60.f});
                } else if (t<60) { e.type=EnemyType::BASIC; e.shape.setSize({28.f,28.f}); e.hp=1; e.shape.setFillColor(sf::Color::Red); e.shape.setOrigin({14.f,14.f}); e.shape.setPosition({randf(20, WINDOW_WIDTH-20), -40.f});} 
                else if (t<85) { e.type=EnemyType::ZIGZAG; e.shape.setSize({28.f,28.f}); e.hp=1.5f; e.shape.setFillColor(sf::Color::Magenta); e.shape.setOrigin({14.f,14.f}); e.shape.setPosition({randf(20, WINDOW_WIDTH-20), -40.f});} 
                else { e.type=EnemyType::SHOOTER; e.shape.setSize({28.f,28.f}); e.hp=2.f; e.shape.setFillColor(sf::Color::Yellow); e.shape.setOrigin({14.f,14.f}); e.shape.setPosition({randf(20, WINDOW_WIDTH-20), -40.f});}
                e.rotationSpeed = randf(-90.f, 90.f); enemies.push_back(e);
            }

            // Enemy update & collisions
            for (size_t i=0; i<enemies.size();) {
                Enemy &E = enemies[i]; E.timer += dt;
                switch (E.type) {
                    case EnemyType::BASIC: E.shape.move({0.f, ENEMY_SPEED*dt}); break;
                    case EnemyType::ZIGZAG: E.shape.move({std::sin(E.timer*4.f)*80.f*dt, ENEMY_SPEED*dt}); break;
                    case EnemyType::SHOOTER: E.shape.move({0.f, ENEMY_SPEED*dt*0.8f}); if (E.timer>1.2f) { E.timer=0.f; /*future: enemy shoots*/ } break;
                    case EnemyType::BOSS: if (E.shape.getPosition().y<120) E.shape.move({0.f, ENEMY_SPEED*dt*0.4f}); else E.shape.rotate(sf::degrees(20.f*dt)); break;
                }
                // coll with bullets
                bool destroyed=false;
                for (auto &b: bullets) if (b.active) {
                    if (E.shape.getGlobalBounds().findIntersection(b.shape.getGlobalBounds())) {
                        b.active=false; E.hp -= 1.f; score += 10; // reward per hit
                        // spawn particles
                        for (auto &p: particles) if (!p.active) { p.active=true; p.shape.setPosition(E.shape.getPosition()); float ang = randf(0, 2*3.14159f); float spd=randf(50,250); p.velocity={std::cos(ang)*spd, std::sin(ang)*spd}; p.lifetime=0.6f; break; }
                        if (res.explodeBuf.getSampleCount()>0) explodeSound.play();
                        if (E.hp<=0) { destroyed=true; break; }
                    }
                }
                if (destroyed) {
                    // chance to drop powerup
                    if (randint(0,100) < 20) {
                        for (auto &pu: powerups) if (!pu.active) { pu.active=true; int t=randint(0,3); pu.type = t==0?PowerType::TRIPLE:(t==1?PowerType::RAPID:(t==2?PowerType::SHIELD:PowerType::HEALTH)); pu.shape.setFillColor(sf::Color::Green); pu.shape.setPosition(E.shape.getPosition()); break; }
                    }
                    enemies.erase(enemies.begin()+i); score += 40; continue;
                }
                // coll with player
                if (!shield && E.shape.getGlobalBounds().findIntersection(player.getGlobalBounds())) { lives--; if (res.explodeBuf.getSampleCount()>0) explodeSound.play(); if (lives<=0) { state=GameState::GAMEOVER; saveHighscore(score); highscore = loadHighscore(); } }
                if (E.shape.getPosition().y > WINDOW_HEIGHT+50) { enemies.erase(enemies.begin()+i); continue; }
                ++i;
            }

            // Powerups
            for (auto &pu: powerups) if (pu.active) {
                pu.shape.move({0.f, 80.f*dt}); pu.lifetime -= dt; if (pu.lifetime<=0) pu.active=false;
                if (pu.shape.getGlobalBounds().findIntersection(player.getGlobalBounds())) {
                    pu.active=false; switch (pu.type) {
                        case PowerType::TRIPLE: triple=true; tripleTimer=8.f; break;
                        case PowerType::RAPID: rapidFire=true; rapidTimer=8.f; break;
                        case PowerType::SHIELD: shield=true; shieldTimer=6.f; break;
                        case PowerType::HEALTH: lives = std::min(lives+1, 5); break;
                        default: break;
                    }
                    if (res.powerBuf.getSampleCount()>0) powerSound.play();
                }
            }

            // Particles update
            for (auto &p: particles) if (p.active) {
                p.shape.move(p.velocity*dt); p.lifetime -= dt; sf::Color c = p.shape.getFillColor(); if (c.a>10) c.a -= 6; p.shape.setFillColor(c); if (p.lifetime<=0) p.active=false; }

            // timers for powerups
            if (triple) { tripleTimer-=dt; if (tripleTimer<=0) triple=false; }
            if (rapidFire) { rapidTimer-=dt; if (rapidTimer<=0) rapidFire=false; }
            if (shield) { shieldTimer-=dt; if (shieldTimer<=0) shield=false; }

            // star layers
            for (auto &L: layers) for (auto &s: L.stars) { s.move({0.f, L.speed*dt}); if (s.getPosition().y > WINDOW_HEIGHT) s.setPosition({randf(0,WINDOW_WIDTH), -2.f}); }

            // update UI
            scoreText.setString("SKOR: " + std::to_string(score)); sf::FloatRect tb = scoreText.getLocalBounds(); scoreText.setPosition({WINDOW_WIDTH - tb.size.x - 20.f, 10.f});
            livesText.setString(std::string("CAN: ")+std::to_string(lives)); livesText.setPosition({10.f, 10.f});
        }

        // DRAW
        window.clear(sf::Color(8,8,18));
        // draw layers
        for (auto &L: layers) for (auto &s: L.stars) window.draw(s);

        if (state==GameState::MENU) {
            titleText.setPosition({(WINDOW_WIDTH- titleText.getLocalBounds().size.x)/2.f, 100.f}); window.draw(titleText);
            menuText.setString("Press [Enter] to Start\nPress [Esc] to toggle Pause during play\nHighscore: "+std::to_string(loadHighscore())); menuText.setPosition({250.f, 220.f}); window.draw(menuText);
        } else if (state==GameState::PAUSED) {
            infoText.setString("PAUSED - Press [Esc] to resume"); infoText.setPosition({(WINDOW_WIDTH-infoText.getLocalBounds().size.x)/2.f, WINDOW_HEIGHT/2.f}); window.draw(infoText);
        } else if (state==GameState::GAMEOVER) {
            infoText.setString("OYUN BITTI\nSKOR: "+std::to_string(score)+"\n[R] - Restart \nHighscore: "+std::to_string(highscore)); infoText.setPosition({(WINDOW_WIDTH-infoText.getLocalBounds().size.x)/2.f, WINDOW_HEIGHT/2.f}); window.draw(infoText);
        }

        // game objects
        if (state==GameState::PLAYING || state==GameState::PAUSED) {
            // draw particles
            for (auto &p: particles) if (p.active) window.draw(p.shape);
            for (auto &b: bullets) if (b.active) window.draw(b.shape);
            for (auto &e: enemies) window.draw(e.shape);
            for (auto &pu: powerups) if (pu.active) window.draw(pu.shape);
            if (shield) { sf::CircleShape sh(28.f); sh.setOrigin({28.f,28.f}); sh.setPosition(player.getPosition()); sh.setFillColor(sf::Color(0,200,255,60)); window.draw(sh); }
            window.draw(player);
            window.draw(scoreText); window.draw(livesText);
        }

        window.display();
    }

    return 0;
}