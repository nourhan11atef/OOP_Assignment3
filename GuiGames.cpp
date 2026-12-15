// =====================================================================================
//  GuiGames.cpp  -  the list of all games shown in the GUI.
//  For every game we say: its board class, its Smart AI class (if any), the player
//  symbols, and how the GUI should draw it.  The game classes themselves are used
//  exactly as the team wrote them (no changes needed for the GUI).
// =====================================================================================
#include "GuiSession.h"

#include "DiamondGame.h"
#include "FiveByFive_Game.h"
#include "FourByFour_Game.h"
#include "FourInARow_Game.h"
#include "InfinityTicTacToe_Game.h"
#include "MemoryXOBoard.h"
#include "MisereGame5.h"
#include "Numerical_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "WordTicTacToe_Game.h"

#include <type_traits>

namespace gui {
namespace {

// Builds one player from the setup screen choice.
// AI = the game's Smart AI class, or void when the game has none (then the GUI never offers it).
template <typename T, typename AI>
std::shared_ptr<bgf::Player<T>> make_player(const PlayerSetup& s, T symbol) {
    const std::string name = s.name.toStdString();
    if (s.type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    if (s.type == bgf::PlayerType::AI) {
        if constexpr (!std::is_void_v<AI>) return std::make_shared<AI>(name, symbol);
        else return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    }
    return std::make_shared<bgf::Player<T>>(name, symbol, bgf::PlayerType::HUMAN);
}

// Returns the "create" function of a game: new board + 2 players -> EngineSession<T>.
template <typename BoardT, typename AI, typename T>
auto factory(T s1, T s2, typename EngineSession<T>::Traits traits) {
    return [=](const PlayerSetup& a, const PlayerSetup& b) -> std::shared_ptr<GameSession> {
        auto board = std::make_shared<BoardT>();
        std::array<std::shared_ptr<bgf::Player<T>>, 2> players{
            make_player<T, AI>(a, s1), make_player<T, AI>(b, s2) };
        return std::make_shared<EngineSession<T>>(board, players, traits);
    };
}

// Traits for normal char boards
EngineSession<char>::Traits char_traits(char blank, std::optional<char> outside = std::nullopt,
                                        std::optional<char> hidden = std::nullopt) {
    EngineSession<char>::Traits t;
    t.blank = blank;
    t.outside = outside;
    t.hidden = hidden;
    t.to_text = [](char v) { return QString(QChar(v)); };
    return t;
}

std::vector<GameInfo> build_games() {
    std::vector<GameInfo> g;

    { // ---------------- #1 SUS
        GameInfo i;
        i.number = 1; i.title = "SUS"; i.tagline = "Make S-U-S, score points";
        i.rules = "Player 1 always places S, Player 2 always places U.\n"
                  "Every S-U-S line you complete scores you a point.\n"
                  "When the board is full, the most points wins.";
        i.style = MarkStyle::Letter; i.symbols = { "S", "U" };
        auto t = char_traits(' ');
        t.scores = [](const bgf::Board<char>& b) -> std::optional<std::pair<int, int>> {
            auto* sus = dynamic_cast<const SUSBoard*>(&b);
            if (!sus) return std::nullopt;
            return std::make_pair(sus->get_score_p1(), sus->get_score_p2());
        };
        i.create = factory<SUSBoard, void>('S', 'U', t);
        g.push_back(i);
    }
    { // ---------------- #2 Four in a row
        GameInfo i;
        i.number = 2; i.title = "Four in a Row"; i.tagline = "Drop it, connect four";
        i.rules = "6 x 7 board. Click any column - your mark falls\n"
                  "to the lowest empty square of that column.\n"
                  "Four in a row (any direction) wins.";
        i.shape = BoardShape::Connect; i.input = InputKind::Column; i.style = MarkStyle::Disc;
        i.symbols = { "X", "O" };
        i.create = factory<FourInARowBoard, void>('X', 'O', char_traits('.'));
        g.push_back(i);
    }
    { // ---------------- #3 5x5
        GameInfo i;
        i.number = 3; i.title = "5 x 5 Tic-Tac-Toe"; i.tagline = "Most three-in-a-rows";
        i.rules = "Players place marks until one square is left (24 moves).\n"
                  "Every three-in-a-row counts.\n"
                  "Whoever has MORE three-in-a-rows wins.";
        i.smart_ai = true; i.symbols = { "X", "O" };
        auto t = char_traits(' ');
        t.extra = [](const bgf::Board<char>& b) {
            return QString("Moves left: %1").arg(qMax(0, 24 - b.get_n_moves()));
        };
        i.create = factory<FiveByFiveBoard, FiveByFiveSmartAI>('X', 'O', t);
        g.push_back(i);
    }
    { // ---------------- #4 Word
        GameInfo i;
        i.number = 4; i.title = "Word Tic-Tac-Toe"; i.tagline = "Spell a 3-letter word";
        i.rules = "Pick a letter (or type it), then click a square.\n"
                  "First to make a valid 3-letter word (from dic.txt)\n"
                  "in a row, column or diagonal wins.";
        i.input = InputKind::Letter; i.style = MarkStyle::Tile; i.smart_ai = true;
        i.symbols = { "A-Z", "A-Z" };
        i.create = factory<WordTicTacToeBoard, WordSmartAI>('A', 'A', char_traits(' '));
        g.push_back(i);
    }
    { // ---------------- #5 Misere
        GameInfo i;
        i.number = 5; i.title = "Misere Tic-Tac-Toe"; i.tagline = "Three in a row = you LOSE";
        i.rules = "Classic 3 x 3 board, upside-down goal:\n"
                  "if YOU complete three in a row, you lose!\n"
                  "Force your opponent to do it. Full board = draw.";
        i.smart_ai = true; i.symbols = { "X", "O" };
        i.create = factory<MisereBoard, MisereAI>('X', 'O', char_traits(' '));
        g.push_back(i);
    }
    { // ---------------- #6 Diamond
        GameInfo i;
        i.number = 6; i.title = "Diamond Tic-Tac-Toe"; i.tagline = "A line of 3 + a line of 4";
        i.rules = "5 x 5 board turned into a diamond.\n"
                  "Win by having a line of THREE and a line of FOUR\n"
                  "in different directions (they may share one mark).";
        i.shape = BoardShape::Diamond; i.smart_ai = true; i.symbols = { "X", "O" };
        i.create = factory<diamond_board, AIDiaomond>('X', 'O', char_traits(' '));
        g.push_back(i);
    }
    { // ---------------- #7 4x4
        GameInfo i;
        i.number = 7; i.title = "4 x 4 Tic-Tac-Toe"; i.tagline = "Slide your tokens";
        i.rules = "Each player starts with 4 tokens.\n"
                  "Click one of YOUR tokens, then an empty neighbour\n"
                  "(up/down/left/right). Three in a row wins.";
        i.input = InputKind::Slide; i.smart_ai = true; i.symbols = { "X", "O" };
        i.create = factory<FourByFourBoard, FourByFourMinimaxPlayer>('X', 'O', char_traits(' '));
        g.push_back(i);
    }
    { // ---------------- #8 Pyramid
        GameInfo i;
        i.number = 8; i.title = "Pyramid Tic-Tac-Toe"; i.tagline = "Climb the pyramid";
        i.rules = "Pyramid board: 5 squares at the base, 3 in the middle,\n"
                  "1 at the top. Three in a row horizontally,\n"
                  "vertically or diagonally wins.";
        i.shape = BoardShape::Pyramid; i.smart_ai = true; i.symbols = { "X", "O" };
        i.create = factory<PyramidBoard, PyramidMinimaxPlayer>('X', 'O', char_traits('.', '#'));
        g.push_back(i);
    }
    { // ---------------- #9 Numerical (int board!)
        GameInfo i;
        i.number = 9; i.title = "Numerical Tic-Tac-Toe"; i.tagline = "Make a line sum to 15";
        i.rules = "Player 1 uses odd numbers (1 3 5 7 9),\n"
                  "Player 2 uses even numbers (2 4 6 8). Each number once.\n"
                  "Three numbers in a line that add up to 15 win.";
        i.input = InputKind::Number; i.style = MarkStyle::Number; i.group_game = true;
        i.symbols = { "ODD", "EVEN" };
        EngineSession<int>::Traits t;
        t.blank = 0;
        t.to_text = [](int v) { return QString::number(v); };
        i.create = factory<NumericalBoard, void>(ODD_PLAYER, EVEN_PLAYER, t);
        g.push_back(i);
    }
    { // ---------------- #11 Infinity
        GameInfo i;
        i.number = 11; i.title = "Infinity Tic-Tac-Toe"; i.tagline = "Old marks vanish";
        i.rules = "After 6 marks are on the board, the OLDEST mark\n"
                  "vanishes every turn (the faded one).\n"
                  "Get three in a row before your marks disappear.";
        i.fades_oldest = true; i.group_game = true; i.symbols = { "X", "O" };
        i.create = factory<InfinityBoard, void>('X', 'O', char_traits(' '));
        g.push_back(i);
    }
    { // ---------------- #13 Memory
        GameInfo i;
        i.number = 13; i.title = "Memory Tic-Tac-Toe"; i.tagline = "Marks hide - remember!";
        i.rules = "Every mark is hidden the moment it is placed.\n"
                  "Remember where everything is...\n"
                  "Three of your hidden marks in a row wins.";
        i.group_game = true; i.symbols = { "X", "O" };
        i.create = factory<MemoryXOBoard, void>('X', 'O', char_traits(' ', std::nullopt, '#'));
        g.push_back(i);
    }
    return g;
}

} // namespace

const std::vector<GameInfo>& all_games() {
    static const std::vector<GameInfo> games = build_games();
    return games;
}

} // namespace gui
