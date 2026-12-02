/*
 * @author: YuZhangWang
 * @date: 2022-06-18 15:44:45
 * @link: https://yuzhang.wang/
 *
 * 原程序作者：yinggcy
 * 本版本保留原游戏玩法，并重写输入、碰撞检测、渲染和状态管理。
 */

#include <algorithm>
#include <array>
#include <chrono>
#include <conio.h>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>

namespace
{
constexpr int BoardSize = 30;
constexpr int InitialSnakeLength = 3;
constexpr int MaximumDifficulty = 8;
constexpr int ScorePerFood = 10;

enum class DirectionCode
{
    Up = 1,
    Down,
    Left,
    Right
};

struct Cell
{
    int Row;
    int Column;

    bool operator==(const Cell& Right) const
    {
        return Row == Right.Row && Column == Right.Column;
    }
};

class SnakeGame
{
public:
    bool ShowWelcomeMenu()
    {
        while (true)
        {
            std::system("cls");
            std::cout << "\n\n\n\t\t\t\t贪吃蛇\n\n"
                      << "\t\t\t  1. 普通模式" << (IsAdventureMode ? "" : "  *") << "\n"
                      << "\t\t\t  2. 冒险模式" << (IsAdventureMode ? "  *" : "") << "\n\n"
                      << "\t\t  使用方向键切换，回车确认，Q 退出。\n";

            const int FirstKey = _getch();
            if (FirstKey == 'q' || FirstKey == 'Q' || FirstKey == 27)
            {
                return false;
            }
            if (FirstKey == 13)
            {
                return true;
            }
            if (FirstKey != 0 && FirstKey != 224)
            {
                continue;
            }

            const int ExtendedKey = _getch();
            if (ExtendedKey == 72 || ExtendedKey == 80)
            {
                IsAdventureMode = !IsAdventureMode;
            }
        }
    }

    void Run()
    {
        while (true)
        {
            if (!ShowWelcomeMenu())
            {
                return;
            }

            if (!IsAdventureMode && !ReadDifficulty())
            {
                return;
            }

            InitializeGame();
            PlayRound();

            std::cout << "\n\t游戏结束：" << GameOverReason << "\n"
                      << "\t最终得分：" << Score << "\n\n"
                      << "\t按 R 重新开始，按其他任意键退出。";
            const int Choice = _getch();
            if (Choice != 'r' && Choice != 'R')
            {
                return;
            }
        }
    }

private:
    bool IsAdventureMode = false;
    bool IsPaused = false;
    bool ShouldQuit = false;
    bool HasEatenFood = false;
    int Difficulty = 1;
    int Score = 0;
    int CurrentGrade = 1;
    DirectionCode CurrentDirection = DirectionCode::Right;
    DirectionCode PendingDirection = DirectionCode::Right;
    Cell FoodPosition{BoardSize / 2, BoardSize / 2 + 5};
    std::deque<Cell> SnakeBody;
    std::string GameOverReason;

    bool ReadDifficulty()
    {
        std::system("cls");
        std::cout << "\n\n\n\t\t请输入游戏级别（1 到 8）：";
        while (true)
        {
            const int Key = _getch();
            if (Key >= '1' && Key <= '8')
            {
                Difficulty = Key - '0';
                return true;
            }
            if (Key == 27 || Key == 'q' || Key == 'Q')
            {
                return false;
            }
        }
    }

    void InitializeGame()
    {
        IsPaused = false;
        ShouldQuit = false;
        HasEatenFood = false;
        Score = 0;
        CurrentGrade = 1;
        CurrentDirection = DirectionCode::Right;
        PendingDirection = DirectionCode::Right;
        GameOverReason.clear();
        SnakeBody.clear();

        const int CenterRow = BoardSize / 2;
        const int CenterColumn = BoardSize / 2;
        for (int Index = 0; Index < InitialSnakeLength; ++Index)
        {
            SnakeBody.push_back({CenterRow, CenterColumn - Index});
        }
        SpawnFood();
    }

    void PlayRound()
    {
        Render();
        while (GameOverReason.empty() && !ShouldQuit)
        {
            ReadInput();
            if (ShouldQuit)
            {
                return;
            }

            if (!IsPaused)
            {
                UpdateGame();
                Render();
            }
            else
            {
                Render();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(GetStepDelay()));
        }
    }

    void ReadInput()
    {
        while (_kbhit())
        {
            const int FirstKey = _getch();
            if (FirstKey == 27 || FirstKey == 'q' || FirstKey == 'Q')
            {
                ShouldQuit = true;
                return;
            }
            if (FirstKey == ' ')
            {
                IsPaused = !IsPaused;
                continue;
            }
            if (FirstKey != 0 && FirstKey != 224)
            {
                continue;
            }

            const int DirectionKey = _getch();
            DirectionCode RequestedDirection = PendingDirection;
            switch (DirectionKey)
            {
            case 72:
                RequestedDirection = DirectionCode::Up;
                break;
            case 80:
                RequestedDirection = DirectionCode::Down;
                break;
            case 75:
                RequestedDirection = DirectionCode::Left;
                break;
            case 77:
                RequestedDirection = DirectionCode::Right;
                break;
            default:
                continue;
            }

            if (!AreOpposite(PendingDirection, RequestedDirection))
            {
                PendingDirection = RequestedDirection;
            }
        }
    }

    void UpdateGame()
    {
        CurrentDirection = PendingDirection;
        const Cell NextHead = GetNextHead(SnakeBody.front(), CurrentDirection);
        if (!IsInsideBoard(NextHead))
        {
            GameOverReason = "撞到了边界";
            return;
        }

        HasEatenFood = NextHead == FoodPosition;
        if (WillCollideWithBody(NextHead, HasEatenFood))
        {
            GameOverReason = "撞到了自己的身体";
            return;
        }

        SnakeBody.push_front(NextHead);
        if (HasEatenFood)
        {
            Score += ScorePerFood;
            UpdateGrade();
            if (!SpawnFood())
            {
                GameOverReason = "棋盘已被完全占满，你赢了";
            }
        }
        else
        {
            SnakeBody.pop_back();
        }
    }

    bool WillCollideWithBody(const Cell& NextHead, bool WillEat) const
    {
        const std::size_t CheckedLength = WillEat ? SnakeBody.size() : SnakeBody.size() - 1;
        for (std::size_t Index = 0; Index < CheckedLength; ++Index)
        {
            if (SnakeBody[Index] == NextHead)
            {
                return true;
            }
        }
        return false;
    }

    void UpdateGrade()
    {
        if (!IsAdventureMode)
        {
            CurrentGrade = Difficulty;
            return;
        }
        CurrentGrade = std::min(MaximumDifficulty, Score / 50 + 1);
    }

    int GetStepDelay() const
    {
        if (IsAdventureMode)
        {
            return std::max(50, 500 - Score * 4);
        }

        static constexpr std::array<int, MaximumDifficulty> DelaysByDifficulty{800, 600, 500, 420, 320, 240, 160, 100};
        return DelaysByDifficulty[Difficulty - 1];
    }

    bool SpawnFood()
    {
        std::vector<Cell> EmptyCells;
        EmptyCells.reserve(BoardSize * BoardSize);
        for (int Row = 1; Row < BoardSize - 1; ++Row)
        {
            for (int Column = 1; Column < BoardSize - 1; ++Column)
            {
                const Cell Candidate{Row, Column};
                if (std::find(SnakeBody.begin(), SnakeBody.end(), Candidate) == SnakeBody.end())
                {
                    EmptyCells.push_back(Candidate);
                }
            }
        }

        if (EmptyCells.empty())
        {
            return false;
        }
        FoodPosition = EmptyCells[static_cast<std::size_t>(std::rand()) % EmptyCells.size()];
        return true;
    }

    void Render() const
    {
        std::array<char, BoardSize * BoardSize> Board{};
        Board.fill(' ');

        for (int Index = 0; Index < BoardSize; ++Index)
        {
            Board[ToBoardIndex(0, Index)] = '*';
            Board[ToBoardIndex(BoardSize - 1, Index)] = '*';
            Board[ToBoardIndex(Index, 0)] = '*';
            Board[ToBoardIndex(Index, BoardSize - 1)] = '*';
        }

        Board[ToBoardIndex(FoodPosition.Row, FoodPosition.Column)] = '%';
        for (std::size_t Index = SnakeBody.size(); Index-- > 0;)
        {
            Board[ToBoardIndex(SnakeBody[Index].Row, SnakeBody[Index].Column)] = 'O';
        }
        Board[ToBoardIndex(SnakeBody.front().Row, SnakeBody.front().Column)] = '@';

        std::ostringstream Frame;
        Frame << "\n";
        for (int Row = 0; Row < BoardSize; ++Row)
        {
            Frame << '\t';
            for (int Column = 0; Column < BoardSize; ++Column)
            {
                Frame << Board[ToBoardIndex(Row, Column)] << ' ';
            }

            if (Row == BoardSize / 4)
            {
                Frame << "\t得分：" << Score;
            }
            if (Row == BoardSize / 4 + 3)
            {
                Frame << "\t等级：" << CurrentGrade << " / " << MaximumDifficulty;
            }
            if (Row == BoardSize / 4 + 6)
            {
                Frame << "\t空格暂停，" << (IsPaused ? "当前已暂停" : "Q 退出");
            }
            Frame << '\n';
        }

        std::system("cls");
        std::cout << Frame.str();
    }

    static int ToBoardIndex(int Row, int Column)
    {
        return Row * BoardSize + Column;
    }

    static bool IsInsideBoard(const Cell& Position)
    {
        return Position.Row > 0 && Position.Row < BoardSize - 1 && Position.Column > 0 &&
               Position.Column < BoardSize - 1;
    }

    static Cell GetNextHead(const Cell& Head, DirectionCode Direction)
    {
        switch (Direction)
        {
        case DirectionCode::Up:
            return {Head.Row - 1, Head.Column};
        case DirectionCode::Down:
            return {Head.Row + 1, Head.Column};
        case DirectionCode::Left:
            return {Head.Row, Head.Column - 1};
        case DirectionCode::Right:
            return {Head.Row, Head.Column + 1};
        }
        return Head;
    }

    static bool AreOpposite(DirectionCode Left, DirectionCode Right)
    {
        return (Left == DirectionCode::Up && Right == DirectionCode::Down) ||
               (Left == DirectionCode::Down && Right == DirectionCode::Up) ||
               (Left == DirectionCode::Left && Right == DirectionCode::Right) ||
               (Left == DirectionCode::Right && Right == DirectionCode::Left);
    }
};

void HideConsoleCursor()
{
    const HANDLE ConsoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO CursorInformation{};
    if (GetConsoleCursorInfo(ConsoleHandle, &CursorInformation))
    {
        CursorInformation.bVisible = FALSE;
        SetConsoleCursorInfo(ConsoleHandle, &CursorInformation);
    }
}
}  // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    HideConsoleCursor();

    SnakeGame Game;
    Game.Run();
    return 0;
}
