#include <iostream>
#include <vector>
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <algorithm>
#include <string>
const int SCREEN_WIDTH = 1920; //размер окна
const int SCREEN_HEIGHT = 1080;
const int GROUND_Y = 800; // Положение земли
class Sprite {
public:
	SDL_Texture* texture;
	int frameWidth;
	int frameHeight;
	int numFrames;
	Sprite() : texture(nullptr), frameWidth(0), frameHeight(0),
		numFrames(0) {
	}
};
class GameObject { //класс объектов
public:
	SDL_Rect rect;
	double speed;
	GameObject(int x, int y, int w, int h, double spd)
		: rect{ x, y, w, h }, speed(spd) {
	}
	virtual void move() = 0;
	virtual void render(SDL_Renderer* renderer, Sprite& sprite) = 0;
};
class Cactus : public GameObject {
public:
	int type;
	Cactus(int x, int y, int w, int h, double spd, int t)
		: GameObject(x, y, w, h, spd), type(t) {
	}
	void move() override {
		rect.x -= speed;
	}
	void render(SDL_Renderer* renderer, Sprite& sprite) override
	{
		SDL_Rect srcRect = { type * sprite.frameWidth, 0, sprite.frameWidth, sprite.frameHeight };
		SDL_RenderCopy(renderer, sprite.texture, &srcRect, &rect);
	}
};
class Dino : public GameObject {
public:
	bool isJumping;
	int jumpHeight;
	int jumpSpeed;
	int groundY;
	int frame;
	int frameTime;
	Dino(int x, int y, int w, int h, int spd, int jumpH, int
		jumpSpd, int groundY)
		: GameObject(x, y, w, h, spd), isJumping(false),
		jumpHeight(jumpH), jumpSpeed(jumpSpd),
		groundY(groundY), frame(0), frameTime(0) {
	}
	void move() override {
		frameTime++;
		if (frameTime >= 10) {
			frame = (frame + 1) % 2;
			frameTime = 0;
		}
		if (isJumping) {
			rect.y -= jumpSpeed;
			if (rect.y <= groundY - jumpHeight) {
				jumpSpeed = -jumpSpeed;
			}
			if (rect.y >= groundY - rect.h) {
				isJumping = false;
				rect.y = groundY - rect.h;
				jumpSpeed = abs(jumpSpeed);
			}
		}
	}
	void jump() {
		if (!isJumping) {
			isJumping = true;
		}
	}
	void render(SDL_Renderer* renderer, Sprite& sprite) override
	{
		SDL_Rect srcRect = { frame * sprite.frameWidth, 0,
	   sprite.frameWidth, sprite.frameHeight };
			SDL_RenderCopy(renderer, sprite.texture, &srcRect,
				&rect);
	}
};
SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
Sprite dinoSprite;
Sprite cactusSprite;
SDL_Texture* backgroundTexture = nullptr;
Mix_Music* music = nullptr;
Mix_Chunk* jumpSound = nullptr;
Mix_Chunk* collisionSound = nullptr;
Dino dino(100, GROUND_Y - 100, 100, 100, 0, 450, 10, GROUND_Y);
std::vector<Cactus> cacti;
bool init() {
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		std::cerr << "SDL could not initialize! SDL Error: " <<
			SDL_GetError() << std::endl;
		return false;
	}
	window = SDL_CreateWindow("Dino Run",
		SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
		SCREEN_WIDTH, SCREEN_HEIGHT,
		SDL_WINDOW_SHOWN);
	if (window == nullptr) {
		std::cerr << "Window could not be created! SDL Error: " <<
			SDL_GetError() << std::endl;
		return false;
	}
	renderer = SDL_CreateRenderer(window, -1,
		SDL_RENDERER_ACCELERATED);
	if (renderer == nullptr) {
		std::cerr << "Renderer could not be created! SDL Error: "
			<< SDL_GetError() << std::endl;
		return false;
	}
	int imgFlags = IMG_INIT_PNG;
	if (!(IMG_Init(imgFlags) & imgFlags)) {
		std::cerr << "SDL_image could not initialize! SDL_image Error: " << IMG_GetError() << std::endl;
			return false;
	}
	if (TTF_Init() == -1) {
		std::cerr << "Failed to initialize SDL_ttf! SDL_ttf Error: " << TTF_GetError() << std::endl;
			return false;
	}
		// Инициализация SDL_mixer
		if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
			std::cerr << "SDL_mixer could not initialize! SDL_mixer Error: " << Mix_GetError() << std::endl;
				return false;
		}
	return true;
}
SDL_Texture* loadTexture(const std::string& path) {
	SDL_Texture* newTexture = nullptr;
	SDL_Surface* loadedSurface = IMG_Load(path.c_str());
	if (loadedSurface == nullptr) {
		std::cerr << "Unable to load image " << path << "! SDL_image Error : " << IMG_GetError() << std::endl;
	}
	else {
		// Установка цвета для прозрачности
		SDL_SetColorKey(loadedSurface, SDL_TRUE,
			SDL_MapRGB(loadedSurface->format, 0, 0, 0));
		newTexture = SDL_CreateTextureFromSurface(renderer,
			loadedSurface);
		if (newTexture == nullptr) {
			std::cerr << "Unable to create texture from " << path
				<< "! SDL Error: " << SDL_GetError() << std::endl;
		}
		else {
			// Устанавливаем режим смешивания для текстуры
			SDL_SetTextureBlendMode(newTexture,
				SDL_BLENDMODE_BLEND);
		}
		SDL_FreeSurface(loadedSurface);
	}
	return newTexture;
}
bool loadMedia() {
	dinoSprite.texture = loadTexture("DINOS.png");
	dinoSprite.frameWidth = 100;
	dinoSprite.frameHeight = 100;
	dinoSprite.numFrames = 2;
	cactusSprite.texture = loadTexture("CACTUS.png");
	cactusSprite.frameWidth = 60;
	cactusSprite.frameHeight = 120;
	cactusSprite.numFrames = 2;
	backgroundTexture = loadTexture("background.png");
	if (dinoSprite.texture == nullptr || cactusSprite.texture ==
		nullptr || backgroundTexture == nullptr) {
		return false;
	}
	// Загрузка звуков
	music = Mix_LoadMUS("background_music.mp3");
	if (music == nullptr) {
		std::cerr << "Failed to load background music! SDL_mixer Error: " << Mix_GetError() << std::endl;
	}
	jumpSound = Mix_LoadWAV("jump_sound.wav");
	if (jumpSound == nullptr) {
		std::cerr << "Failed to load jump sound effect! SDL_mixer Error: " << Mix_GetError() << std::endl;
	}
	collisionSound = Mix_LoadWAV("collision_sound.wav");
	if (collisionSound == nullptr) {
		std::cerr << "Failed to load collision sound effect! SDL_mixer Error : " << Mix_GetError() << std::endl;
	}
	//воспроизведение фоновой музыки
	Mix_PlayMusic(music, -1);
	return true;
}
void close() { // Освобождение памяти
	if (dinoSprite.texture != nullptr) {
		SDL_DestroyTexture(dinoSprite.texture);
		dinoSprite.texture = nullptr;
	}
	if (cactusSprite.texture != nullptr) {
		SDL_DestroyTexture(cactusSprite.texture);
		cactusSprite.texture = nullptr;
	}
	if (backgroundTexture != nullptr) {
		SDL_DestroyTexture(backgroundTexture);
		backgroundTexture = nullptr;
	}
	if (renderer != nullptr) {
		SDL_DestroyRenderer(renderer);
		renderer = nullptr;
	}
	if (window != nullptr) {
		SDL_DestroyWindow(window);
		window = nullptr;
	}
	Mix_FreeMusic(music);
	Mix_FreeChunk(jumpSound);
	Mix_FreeChunk(collisionSound);
	Mix_Quit();
	IMG_Quit();
	TTF_Quit();
	SDL_Quit();
}
void drawText(const std::string& text, int x, int y, int fontSize,
	SDL_Color color) { //подключение шрифта
	TTF_Font* font = TTF_OpenFont("ArialMT.ttf", fontSize);
	if (font == nullptr) {
		std::cerr << "Failed to load font! SDL_ttf Error: " <<
			TTF_GetError() << std::endl;
		return;
	}
	SDL_Surface* textSurface = TTF_RenderUTF8_Solid(font,
		text.c_str(), color);
	if (textSurface == nullptr) {
		std::cerr << "Unable to render text surface! SDL_ttf Error: " << TTF_GetError() << std::endl;
			TTF_CloseFont(font);
		return;
	}
	SDL_Texture* textTexture =
		SDL_CreateTextureFromSurface(renderer, textSurface);
	if (textTexture == nullptr) {
		std::cerr << "Unable to create texture from rendered text! SDL Error : " << SDL_GetError() << std::endl;
		SDL_FreeSurface(textSurface);
		TTF_CloseFont(font);
		return;
	}
	SDL_Rect textRect = { x, y, textSurface->w, textSurface->h };
	SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
	//очистка памяти
	SDL_DestroyTexture(textTexture);
	SDL_FreeSurface(textSurface);
	TTF_CloseFont(font);
}
void createCactus(int baseSpeed) {
	int type = 0; //rand() % 2;
	int width = (type == 0) ? cactusSprite.frameWidth :
		cactusSprite.frameWidth * 2;
	int height = (type == 0) ? cactusSprite.frameHeight :
		cactusSprite.frameHeight * 1.5;
		Cactus cactus(SCREEN_WIDTH, GROUND_Y - height, width, height,
			baseSpeed, type);
	cacti.push_back(cactus);
}
void moveCacti() {
	for (auto it = cacti.begin(); it != cacti.end(); ) {
		it->move();
		if (it->rect.x + it->rect.w < 0) {
			it = cacti.erase(it);
		}
		else {
			++it;
		}
	}
}
void increaseCactusSpeed(std::vector<Cactus>& cacti) {
	//увеличение скорости
	for (auto& cactus : cacti) {
		cactus.speed += 0.01;
	}
}
bool checkCollision(const SDL_Rect& a, const SDL_Rect& b) {
	//проверка столкновения
	int leftA = a.x, rightA = a.x + a.w, topA = a.y, bottomA = a.y
		+ a.h;
	int leftB = b.x, rightB = b.x + b.w, topB = b.y, bottomB = b.y
		+ b.h;
	if (bottomA <= topB || topA >= bottomB || rightA <= leftB ||
		leftA >= rightB) {
		return false;
	}
	return true;
}
void showGameOverScreen(int score) { //GAME OVER
	SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
	SDL_RenderClear(renderer);
	drawText("Игра окончена!", SCREEN_WIDTH / 2 - 200, SCREEN_HEIGHT / 2 - 50, 48, { 255, 0, 0, 255 });
	drawText("Ваш счёт: " + std::to_string(score), SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 + 50, 36, { 255, 0, 0, 255 });
	SDL_RenderPresent(renderer);
	//Нажатие Enter
	SDL_Event event;
	bool enterPressed = false;
	while (!enterPressed) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_KEYDOWN) {
				if (event.key.keysym.sym == SDLK_RETURN) {
					enterPressed = true;
				}
			}
		}
	}
}
int main(int argc, char* args[]) {
	SDL_SetMainReady();
	//проверки
	if (!init()) {
		std::cerr << "Failed to initialize!" << std::endl;
		return 1;
	}
	if (!loadMedia()) {
		std::cerr << "Failed to load media!" << std::endl;
		close();
		return 1;
	}
	bool quit = false;
	SDL_Event e;
	int score = 0;
	int scorePerSecond = 1;
	Uint32 startTime = SDL_GetTicks();
	Uint32 lastCactusSpawn = 0;
	int cactusSpawnInterval = 2000; //частота кактусов
	int baseCactusSpeed = 5;
	Uint32 lastSpeedIncrease = SDL_GetTicks(); // Время последнего увеличения скорости
	SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
	SDL_RenderClear(renderer);
	drawText("Dino Run", SCREEN_WIDTH / 2 - 150, 100, 52, { 0, 0, 0, 255 });
	drawText("Цель: Уехать как можно дальше, перепрыгивая через кактусы", SCREEN_WIDTH / 2 - 400, 300, 28, { 0, 0, 0, 255 });
	drawText("Управление: Пробел - прыжок, Enter - начать игру.", SCREEN_WIDTH / 2 - 350, 400, 28, { 0, 0, 0, 255 });
	SDL_RenderPresent(renderer);
	//Нажатие Enter
	SDL_Event event;
	bool enterPressed = false;
	while (!enterPressed) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_KEYDOWN) {
				if (event.key.keysym.sym == SDLK_RETURN) {
					enterPressed = true;
				}
			}
		}
	}
	while (!quit) {
		while (SDL_PollEvent(&e) != 0) {
			if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN &&
				e.key.keysym.sym == SDLK_ESCAPE)) {
				quit = true;
			}
			else if (e.type == SDL_KEYDOWN) {
				if (e.key.keysym.sym == SDLK_SPACE) {
					dino.jump();
					Mix_PlayChannel(-1, jumpSound, 0); //Воспроизведение звука прыжка
				}
			}
		}
		dino.move();
		Uint32 currentTime = SDL_GetTicks();
		// Увеличиваем скорость каждые 5 секунд
		if (currentTime - lastSpeedIncrease >= 5000) {
			increaseCactusSpeed(cacti);
			lastSpeedIncrease = currentTime;
		}
		//увеличиваем частоту
		if (currentTime - lastCactusSpawn >= cactusSpawnInterval)
		{
			createCactus(baseCactusSpeed);
			lastCactusSpawn = currentTime;
			cactusSpawnInterval = std::max(950.0, cactusSpawnInterval - 20.0); //-20 standart
		}
		moveCacti();
		score += scorePerSecond;
		if ((currentTime - startTime) / 10000 > (scorePerSecond / 10 - 1)) {
			scorePerSecond++;
		}
		for (const auto& cactus : cacti) {
			if (checkCollision(dino.rect, cactus.rect)) {
				Mix_PlayChannel(-1, collisionSound, 0); //Воспроизведение звука столкновения
					quit = true;
				showGameOverScreen(score); // Показать экран окончания игры
					break;
			}
		}
		SDL_SetRenderDrawColor(renderer, 0xFF, 0xFF, 0xFF, 0xFF);
		SDL_RenderClear(renderer);
		SDL_RenderCopy(renderer, backgroundTexture, nullptr,
			nullptr);
		SDL_SetRenderDrawColor(renderer, 139, 69, 19, 255);
		SDL_Rect groundRect = { 0, GROUND_Y, SCREEN_WIDTH,
	   SCREEN_HEIGHT - GROUND_Y };
		SDL_RenderFillRect(renderer, &groundRect);
		dino.render(renderer, dinoSprite);
		for (auto& cactus : cacti) {
			cactus.render(renderer, cactusSprite);
		}
		drawText("Счёт: " + std::to_string(score), 10, 10, 32, {255, 255, 0, 255 });
		SDL_RenderPresent(renderer);
		SDL_Delay(10);
	}
	close();
	return 0;
}