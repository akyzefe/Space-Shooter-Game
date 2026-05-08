# 🌌 Neon Space Shooter v2

<p align="center">
  🌍 <b><a href="#english">English</a> | 🇹🇷 <a href="#türkçe">Türkçe</a></b>
</p>

---

<a name="english"></a>
## 🇬🇧 English

![C++](https://img.shields.io/badge/Language-C%2B%2B17-blue?style=flat-square&logo=c%2B%2B)
![SFML](https://img.shields.io/badge/Library-SFML_2.5%2B-8CC445?style=flat-square&logo=sfml)
![Status](https://img.shields.io/badge/Status-Completed-success?style=flat-square)

### 📝 About the Project
Neon Space Shooter is a 2D top-down arcade survival game developed purely in C++ using the **SFML** (Simple and Fast Multimedia Library). The project demonstrates core game development principles without relying on commercial game engines, focusing on performance, state management, and memory efficiency.

### ✨ Technical Features
- **Object Pooling:** Bullets and particle systems are pre-allocated in vectors (`std::vector`) to prevent memory fragmentation and expensive runtime allocations.
- **Game State Machine:** Clean separation of `MENU`, `PLAYING`, `PAUSED`, and `GAMEOVER` states.
- **Enemy AI & Variations:** Implemented polymorphic-like behavior for different enemy types (`BASIC`, `ZIGZAG`, `SHOOTER`, `BOSS`) using switch-case routing.
- **Dynamic Power-ups:** Modular power-up system (Triple Shot, Rapid Fire, Shield, Health) utilizing struct-based entity properties.
- **Visuals & Polish:** 3-layer Parallax starfield background and a custom mathematical particle system for explosions.
- **Persistent Highscore:** File I/O operations (`std::ifstream` / `std::ofstream`) to save and load highscores.

### 🎮 Controls
- **WASD / Arrows:** Move Spaceship
- **Space:** Shoot
- **Esc:** Pause / Resume
- **R:** Restart (on Game Over)

---

<a name="türkçe"></a>
## 🇹🇷 Türkçe

### 📝 Proje Hakkında
Neon Space Shooter, ticari bir oyun motoru kullanılmadan, tamamen **C++** ve **SFML** kütüphanesi ile geliştirilmiş 2D yukarıdan bakışlı (top-down) bir arcade hayatta kalma oyunudur. Projenin ana odak noktası; performans optimizasyonları, durum yönetimi (state management) ve bellek verimliliği gibi temel oyun programlama prensiplerini sergilemektir.

### ✨ Teknik Özellikler
- **Object Pooling (Nesne Havuzu):** Mermi ve parçacık (particle) sistemleri, çalışma zamanında belleği yormamak (memory fragmentation'ı önlemek) için önceden `std::vector` içinde tahsis edilmiştir.
- **Oyun Durum Makinesi:** `MENU`, `PLAYING`, `PAUSED` ve `GAMEOVER` durumları arasında güvenli geçiş mimarisi.
- **Düşman Çeşitliliği:** `BASIC`, `ZIGZAG`, `SHOOTER` ve `BOSS` gibi farklı davranış paternlerine sahip düşman algoritmaları.
- **Dinamik Güçlendiriciler:** Yapı (struct) tabanlı modüler Power-up sistemi (Üçlü Atış, Seri Ateş, Kalkan, Can).
- **Görsel Efektler:** Matematiksel olarak hesaplanan 3 katmanlı Paralaks arka plan ve patlama anları için özel parçacık (particle) sistemi.
- **Kalıcı Skor Sistemi:** C++ dosya okuma/yazma işlemleri (`std::ifstream` / `std::ofstream`) ile en yüksek skorun diske kaydedilmesi.

### 🎮 Kontroller
- **WASD / Yön Tuşları:** Gemiyi Hareket Ettir
- **Boşluk (Space):** Ateş Et
- **Esc:** Oyunu Duraklat / Devam Et
- **R:** Yeniden Başlat (Oyun bittiğinde)

## 📬 Contact / İletişim
[Efe Akyüz] - [https://www.linkedin.com/in/efe-aky%C3%BCz-b31236308/] - [akyz.efe@gmail.com]
