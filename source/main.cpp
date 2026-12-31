#include "SDL3/SDL_events.h"
#include "SDL3/SDL_render.h"
#include <cstdio>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <array>
#include <random>
#ifdef _DEBUG
#define DEBUG(x) x
#else
#define DEBUG(x)
#endif

class Card {
    bool visible = false;
public:
    enum Rank { ACE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE, TEN, JACK, QUEEN, KING};
    enum Suit { CLUBS, DIAMONDS, HEARTS, SPADES, JOKER };
private:
    Rank rank;
    Suit suit;
public:
    Card(Rank rank = Rank::ACE, Suit suit = Suit::CLUBS, bool visible = false): rank(rank), suit(suit), visible(visible) {}
    Rank GetRank() const {
        if (visible)
            return rank;
        return THREE;
    }
    Suit GetSuit() const {
        if (visible)
            return suit;
        return JOKER;
    }
    bool IsRed() const {
        return suit == DIAMONDS || suit == HEARTS;
    }
    void SetVisible(bool _visible) {
        this->visible = _visible;
    }
    bool IsVisible() const {
        return visible;
    }

};

SDL_Texture* cardAtlas = nullptr;

SDL_Texture* LoadSVGTexture(SDL_Renderer* renderer, const char* path, int width, int height) {
    SDL_IOStream* io = SDL_IOFromFile(path, "rb");
    if (!io) {
        DEBUG(printf("Can't open file \"%s\"", path));
        return nullptr;
    }
    SDL_Surface* surface = IMG_LoadSizedSVG_IO(io, width, height);
    SDL_CloseIO(io);
    if (!surface) {
        DEBUG(printf("can't draw on surface\n"));
        return nullptr;
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    return texture;
}

bool CreateCardAtlas(SDL_Renderer* renderer) {
    cardAtlas = IMG_LoadTexture(renderer, "cards.png");
    float width = 0, height = 0;
    SDL_GetTextureSize(cardAtlas, &width, &height);
    DEBUG(printf("width %.2f height %.2f", width, height));
    return !!cardAtlas;
}

float srcCardW = 0, srcCardH = 0;

struct BoardLayout {
    float cardW = 0.0f;
    float cardH = 0.0f;
    float gapX = 0.0f;
    float marginX = 0.0f;
    float marginY = 0.0f;
    float rowGapY = 0.0f;
    float stackStepOpenY = 0.0f;
    float stackStepClosedY = 0.0f;

    // Координаты верхнего ряда (7 слотов по сетке)
    SDL_FPoint stockPos{};                  // Слот 0: колода
    SDL_FPoint wastePos{};                  // Слот 1: сброс
    std::array<SDL_FPoint, 4> foundationPos{}; // Слоты 3..6: 4 базы (слот 2 пустой для красоты)

    // Координаты начала 7 игровых колонок (tableau)
    std::array<SDL_FPoint, 7> tableauPos{};
};

void RecalculateLayout(BoardLayout& layout, float windowW, float windowH) {
    if (srcCardW <= 0.0f || srcCardH <= 0.0f) return;

    const float aspect = srcCardH / srcCardW;
    const float gapRatioX = 0.15f; // 15% ширины карты между колонками

    // 1. Считаем размер карты с учётом полей (минимум 4% от краёв окна)
    const float usableW = windowW * 0.92f;
    const float maxCardW_byW = usableW / (7.0f + 6.0f * gapRatioX);

    const float usableH = windowH * 0.92f;
    // По высоте нужно: 1 карта сверху + 0.25 зазор + 1 карта внизу + ~12 сдвигов по 0.22 = ~4.9 высоты карты
    const float maxCardH_byH = usableH / 4.9f;
    const float maxCardW_byH = maxCardH_byH / aspect;

    layout.cardW = std::min(maxCardW_byW, maxCardW_byH);
    layout.cardH = layout.cardW * aspect;

    // 2. Считаем отступы и шаги
    layout.gapX = layout.cardW * gapRatioX;
    const float totalTableW = 7.0f * layout.cardW + 6.0f * layout.gapX;

    layout.marginX = (windowW - totalTableW) * 0.5f;
    layout.marginY = windowH * 0.04f;
    layout.rowGapY = layout.cardH * 0.25f;
    layout.stackStepOpenY = layout.cardH * 0.22f;
    layout.stackStepClosedY = layout.cardH * 0.10f;

    // 3. Координаты верхнего ряда (привязаны к тем же 7 столбцам сетки)
    auto colX = [&](int col) {
        return layout.marginX + col * (layout.cardW + layout.gapX);
    };

    layout.stockPos = { colX(0), layout.marginY };
    layout.wastePos = { colX(1), layout.marginY };
    // Столбец 2 пропускаем, чтобы визуально отделить колоду от баз
    for (int i = 0; i < 4; ++i) {
        layout.foundationPos[i] = { colX(3 + i), layout.marginY };
    }

    // 4. Координаты 7 игровых колонок
    const float tableauStartY = layout.marginY + layout.cardH + layout.rowGapY;
    for (int col = 0; col < 7; ++col) {
        layout.tableauPos[col] = { colX(col), tableauStartY };
    }
}

void CalculateSourceCardSize() {
    float width = 0, height = 0;
    if (!SDL_GetTextureSize(cardAtlas, &width, &height) || width == 0 || height == 0) {
        return; // Текстура не загружена или пустая
    }

    // Размер одной карты ВНУТРИ атласа (13 столбцов, 5 строк)
    srcCardW = width / 13.0f;
    srcCardH = height / 5.0f;


}

void DrawCard(SDL_Renderer* renderer, const BoardLayout& layout, const Card& card, float x, float y) {
       

    SDL_FRect srcRect = {
        card.GetRank() * srcCardW,
        card.GetSuit() * srcCardH,
        srcCardW,
        srcCardH
    };

    SDL_FRect dstRect = {
        x,
        y,
        layout.cardW,
        layout.cardH
    };

    SDL_RenderTexture(renderer, cardAtlas, &srcRect, &dstRect);
}

    static std::random_device rd;
    static std::mt19937 g;
 

struct Board {
    std::vector<Card> deck;
    std::array<std::vector<Card>, 7> tableau;
    std::array<std::vector<Card>, 4> foundation;
    std::vector<Card> waste;
    Board() {
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 13; ++j) {
                deck.push_back(Card(static_cast<Card::Rank>(j), static_cast<Card::Suit>(i)));
            }
        }
    }

   void Shuffle() {
        static bool random_was_init = 0;
        if (!random_was_init) {
            g = std::mt19937((rd()));
            random_was_init = true;
        }
        std::shuffle(deck.begin(), deck.end(), g);
        for (int i = 0; i < 7; ++i) {
            for (int j = 0; j < i; ++j) {
                Card hidecard = deck.back();
                tableau[i].push_back(hidecard);
                deck.pop_back();
            }
            Card card = deck.back();
            card.SetVisible(true);
            tableau[i].push_back(card);
            deck.pop_back();
        }
    }
    void Refill() {
        for (;!waste.empty(); waste.pop_back()) {
            Card card = waste.back();
            card.SetVisible(false);
            deck.push_back(card);
        }       

    }
    void GetWaste(int count) {
        
        for (int i = 0; i < count; ++i) {
            Card card = deck.back();
            card.SetVisible(true);
            waste.push_back(card);
            deck.pop_back();
        }
    }

};

bool AABB(float x, float y, float left, float right, float top, float bottom) {
    return (x > left) && (x < right) && (y > top) && (y < bottom); 
}

enum Positions {
        NoWhere,
        Stock,
        Waste,
        Foundation1,
        Foundation2,
        Foundation3,
        Foundation4,
        Tableau1,
        Tableau2,
        Tableau3,
        Tableau4,
        Tableau5,
        Tableau6,
        Tableau7
};

int GetPositionEnum(const BoardLayout& layout, float x, float y, const std::array<float, 7>& tableauYs) {
    
    if (AABB(x, y, layout.stockPos.x, layout.stockPos.x+layout.cardW, layout.stockPos.y, layout.stockPos.y+layout.cardH)) {
        return Stock;
    }

    if (AABB(x, y, layout.wastePos.x, layout.wastePos.x+layout.cardW, layout.wastePos.y, layout.wastePos.y+layout.cardH)) {
        return Waste;
    }
    
    //foundations 
    for (int i = 0; i < 4; ++i) {
        if (AABB(x, y, layout.foundationPos[i].x, layout.foundationPos[i].x+layout.cardW, layout.foundationPos[i].y, layout.foundationPos[i].y+layout.cardH)) {
            return Foundation1+i;
        }
    }

    for (int i = 0; i < 7; ++i) {
        if (AABB(x, y, layout.tableauPos[i].x,layout.tableauPos[i].x+layout.cardW, tableauYs[i],tableauYs[i]+layout.cardH)) {
            return Tableau1+i;
        }
    }

    return NoWhere;
}

struct HitResult {
    int position = NoWhere;
    int cardIndex = -1;
    float cardX = 0.0f;
    float cardY = 0.0f;
};

HitResult CalculateHit(const Board& board, const BoardLayout& layout, float x, float y, bool isDropping) {
    if (AABB(x, y, layout.stockPos.x, layout.stockPos.x + layout.cardW,
                layout.stockPos.y, layout.stockPos.y+layout.cardH)) {
        return { Stock, -1, layout.stockPos.x, layout.stockPos.y };
    }
    if (AABB(x, y,  layout.wastePos.x, layout.wastePos.x + layout.cardW,
                    layout.wastePos.y, layout.wastePos.y + layout.cardH)) {
        if (!isDropping && board.waste.empty()) return {};
        return { Waste, static_cast<int>(board.waste.size()) - 1, layout.wastePos.x, layout.wastePos.y };
    }
    for (int i = 0; i < 4; ++i) {
        float fx = layout.foundationPos[i].x;
        float fy = layout.foundationPos[i].y;
        if (AABB(x, y, fx, fx + layout.cardW, fy, fy + layout.cardH)) {
            if (!isDropping && board.foundation[i].empty()) return {};
            return { Foundation1 + i, static_cast<int>(board.foundation[i].size()) - 1, fx, fy };
        }
    }
    for (int col = 0; col < 7; ++col) {
        const auto& pile = board.tableau[col];
        float colX = layout.tableauPos[col].x;
        float startY = layout.tableauPos[col].y;

        // Быстрая отсечка по X
        if (x <= colX || x >= colX + layout.cardW) continue;

        // Пустая колонка: при отпускании (isDropping) разрешаем положить Короля
        if (pile.empty()) {
            if (isDropping && y > startY && y < startY + layout.cardH) {
                return { Tableau1 + col, -1, colX, startY };
            }
            continue;
        }

        // Вычисляем Y-координату каждой карты в столбце
        std::vector<float> cardYs(pile.size());
        float curY = startY;
        for (size_t idx = 0; idx < pile.size(); ++idx) {
            cardYs[idx] = curY;
            curY += pile[idx].IsVisible() ? layout.stackStepOpenY : layout.stackStepClosedY;
        }

        // При отпускании достаточно попасть в любую область столбца от первой до последней карты
        if (isDropping) {
            float bottomY = cardYs.back() + layout.cardH;
            if (y > startY && y < bottomY) {
                return { Tableau1 + col, -1, colX, cardYs.back() };
            }
            continue;
        }

        // При захвате идём снизу вверх, чтобы поймать самую верхнюю визуально карту под курсором
        for (int idx = static_cast<int>(pile.size()) - 1; idx >= 0; --idx) {
            if (AABB(x, y, colX, colX + layout.cardW, cardYs[idx], cardYs[idx] + layout.cardH)) {
                if (!pile[idx].IsVisible()) return {}; // закрытые карты брать нельзя
                return { Tableau1 + col, idx, colX, cardYs[idx] };
            }
        }
    }

    return {};

}

bool TryAutoMoveToFoundation(Board& board, const HitResult& hit) {
    std::vector<Card>* src = nullptr;

    if (hit.position == Waste && !board.waste.empty()) {
        src = &board.waste;
    } else if (hit.position >= Tableau1 && hit.position <= Tableau7) {
        auto& col = board.tableau[hit.position - Tableau1];
        if (!col.empty() && hit.cardIndex == static_cast<int>(col.size()) - 1) {
            src = &col;
        }
    }

    if (!src) return false;
    const Card& card = src->back();

    for (int i = 0; i < 4; ++i) {
        auto& f = board.foundation[i];
        bool canPlace = f.empty()
            ? (card.GetRank() == Card::Rank::ACE)
            : (f.back().GetSuit() == card.GetSuit() && card.GetRank() - f.back().GetRank() == 1);

        if (canPlace) {
            f.push_back(std::move(src->back()));
            src->pop_back();
            if (!src->empty() && hit.position >= Tableau1 && hit.position <= Tableau7) {
                src->back().SetVisible(true);
            }
            return true;
        }
    }
    return false;
}


int main(int argc, char* argv[]) {
    DEBUG(printf("Hello, world, from debug!!"));
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        DEBUG(printf("Error with init video!"));
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer("Solitaire", 1280, 720, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        DEBUG(printf("Error with create window!\n"));
        SDL_Quit();
        return 1;
    }

    //SDL_SetRenderVSync(renderer, 1);
    bool running = true;
    SDL_Event event;

    if (!CreateCardAtlas(renderer)) {
        DEBUG(printf("Error with create card atlas"));
        SDL_Quit();
        return 1;
    }
    

    CalculateSourceCardSize();
    BoardLayout layout;
    RecalculateLayout(layout, 1280, 720);
    bool dragged = false;
    float offsetX = 0, offsetY = 0;
    Board board;
    board.Shuffle();
    std::vector<Card> floatingCards;
    float x = 0, y = 0;
    int from = NoWhere;
    std::vector<Card>* fromCard = nullptr;
    std::array<float, 7> tableauYs;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    bool is_printed = false;
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                RecalculateLayout(layout, event.window.data1, event.window.data2);
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION) {
                if (!dragged) continue;
                x = event.motion.x - offsetX;
                y = event.motion.y - offsetY;

            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    HitResult hit = CalculateHit(board, layout, event.button.x, event.button.y, false);
                    if (!dragged && event.button.clicks == 2) {
                        TryAutoMoveToFoundation(board, hit);
                    }
                    if (!dragged && hit.position >= Waste && event.button.clicks == 1) {
                        fromCard = nullptr;
                        float layoutX = 0;
                        float layoutY = 0;
                        bool hitted = false;
                        if (hit.position >= Foundation1 && hit.position <= Foundation4) {
                            fromCard = &board.foundation[hit.position-Foundation1];
                            if (!fromCard->empty()) {
                                floatingCards.push_back(std::move(fromCard->back()));
                                fromCard->pop_back();
                            }
                       }
                        else if (hit.position >= Tableau1 && hit.position <= Tableau7) {
                            fromCard = &board.tableau[hit.position-Tableau1];
                            floatingCards.assign(
                                    std::make_move_iterator(fromCard->begin() + hit.cardIndex),
                                    std::make_move_iterator(fromCard->end())
                            );
                            fromCard->erase(fromCard->begin() + hit.cardIndex, fromCard->end());
                        }
                        else if (hit.position == Waste) {
                            fromCard = &board.waste;
                            floatingCards.push_back(std::move(fromCard->back()));
                            fromCard->pop_back();
                        }
                        //if (!fromCard->empty())
                        //    fromCard->back().SetVisible(true);
                        offsetX = event.button.x - hit.cardX;
                        offsetY = event.button.y - hit.cardY;
                        x = hit.cardX;
                        y = hit.cardY;
                        from = hit.position;
                        dragged = true;
                    }
                }
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    HitResult hit = CalculateHit(board, layout, event.button.x, event.button.y, true);
                    if (!dragged && hit.position == Stock) {
                        if (board.deck.empty()) {
                            board.Refill();
                        }
                        else board.GetWaste(1);

                    }
                    else if (dragged) {
                        dragged = false;
                        bool moved = false;
                        if (hit.position >= Tableau1 && hit.position <= Tableau7) {
                            auto& targetCol = board.tableau[hit.position-Tableau1];
                            bool canDrop = false;
                            if (targetCol.empty()) {
                                canDrop = floatingCards[0].GetRank() == Card::Rank::KING;
                            }
                            else {
                                const Card& topCard = targetCol.back();
                                bool isOneRankLess = (topCard.GetRank() - floatingCards[0].GetRank() == 1);
                                bool isDiffColor = (topCard.IsRed() != floatingCards[0].IsRed());
                                canDrop = isOneRankLess && isDiffColor;
                            }
                            if (canDrop) {
                                targetCol.insert(targetCol.end(), std::make_move_iterator(floatingCards.begin()), std::make_move_iterator(floatingCards.end())); 
                                moved = true;
                            }
                            else {
                                moved = false;
                            }
                        }

                        if (hit.position >= Foundation1 && hit.position <= Foundation4) {
                            bool canDrop = false;
                            auto& targetFoundation = board.foundation[hit.position-Foundation1];
                            if (floatingCards.size() == 1) {
                               if (targetFoundation.empty()) {
                                    canDrop = (floatingCards[0].GetRank() == Card::Rank::ACE);
                                }
                                else {
                                    canDrop = (floatingCards[0].GetSuit() == targetFoundation.back().GetSuit() && floatingCards[0].GetRank() - targetFoundation.back().GetRank() == 1); 
                                }
 
                            }
                           if (canDrop) {
                                targetFoundation.insert(targetFoundation.end(), std::make_move_iterator(floatingCards.begin()), std::make_move_iterator(floatingCards.end()));
                                moved = true;
                            }
                            else {
                                moved = false;
                            }

                        }
                        if (!moved) {
                            fromCard->insert(fromCard->end(), std::make_move_iterator(floatingCards.begin()), std::make_move_iterator(floatingCards.end()));
                        }
                        else if (!fromCard->empty() && from >= Tableau1 && from <= Tableau7) {
                            fromCard->back().SetVisible(true);
                        }
                        floatingCards.clear();
                        fromCard = nullptr;
                        
                    }
                }
            }
        }
        bool isSolved = true;
        for (int i = 0; i < 4; ++i) {
            if (board.foundation[i].size() != 13) {
                isSolved = false;
                break;
            }
        }
       SDL_SetRenderDrawColor(renderer, 25, 100, 45, 255);
        SDL_RenderClear(renderer);
        if (!board.deck.empty())
            DrawCard(renderer, layout, board.deck.back(), layout.stockPos.x, layout.stockPos.y);
        else {
            SDL_FRect dstRect = {
                layout.stockPos.x,
                layout.stockPos.y,
                layout.cardW,
                layout.cardH
            };
            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 128);
            SDL_RenderFillRect(renderer, &dstRect);
        }
        if (!board.waste.empty())
            DrawCard(renderer, layout, board.waste.back(), layout.wastePos.x, layout.wastePos.y);
        else {
             SDL_FRect dstRect = {
                layout.wastePos.x,
                layout.wastePos.y,
                layout.cardW,
                layout.cardH
            };
            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 128);
            SDL_RenderFillRect(renderer, &dstRect);
        }
        for (int i = 0; i < 4; ++i) {
            if (!board.foundation[i].empty())
                DrawCard(renderer, layout, board.foundation[i].back(), layout.foundationPos[i].x, layout.foundationPos[i].y);
            else {
                SDL_FRect dstRect = {
                    layout.foundationPos[i].x,
                    layout.foundationPos[i].y,
                    layout.cardW,
                    layout.cardH
                };
                SDL_SetRenderDrawColor(renderer, 100, 100, 100, 128);
                SDL_RenderFillRect(renderer, &dstRect);

            }
        }
        for (int i = 0; i < 7; ++i) {
            tableauYs[i] = layout.tableauPos[i].y;
            if (board.tableau[i].empty()) {
                SDL_FRect dstRect = {
                    layout.tableauPos[i].x,
                    layout.tableauPos[i].y,
                    layout.cardW,
                    layout.cardH
                };
                SDL_SetRenderDrawColor(renderer, 100, 100, 100, 128);
                SDL_RenderFillRect(renderer, &dstRect);

            }
            for (std::vector<Card>::iterator iter = board.tableau[i].begin(); iter != board.tableau[i].end(); ++iter) {
                //if (iter+1 == board.tableau[i].end()) {
                //    iter->SetVisible(true);
                //}
                DrawCard(renderer, layout, *iter, layout.tableauPos[i].x, tableauYs[i]);
                if (!iter->IsVisible()) {
                    tableauYs[i] += layout.stackStepClosedY;
                }
                else tableauYs[i] += layout.stackStepOpenY;
            }

        }
        if (dragged) {
            float tempy = y;
            for (auto& card : floatingCards) {
                DrawCard(renderer, layout, card, x, tempy);
                tempy += layout.stackStepOpenY;
            }
        }
        if (isSolved) {
            const SDL_MessageBoxButtonData buttons[] = {
                { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Новая игра" },
                { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 2, "Выход" }
            };

            const SDL_MessageBoxData msgData = {
                SDL_MESSAGEBOX_INFORMATION,
                window,
                "Победа!",
                "Партия завершена. Сыграть ещё раз?",
                SDL_arraysize(buttons),
                buttons,
                nullptr // цветовая схема по умолчанию
            };

            int buttonId = 0;
            if (SDL_ShowMessageBox(&msgData, &buttonId)) {
                if (buttonId == 1) {
                // перезапуск партии
                    board = Board();
                    board.Shuffle();
                    isSolved = false;
                } else if (buttonId == 2) {
                    running = false;
                }
            }
        }
 
        SDL_RenderPresent(renderer);

    }
    
    if (cardAtlas) {
        SDL_DestroyTexture(cardAtlas);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return 0;

}


