#include <raylib.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>


#define SIZE 8
#define CELL_SIZE 80
#define SCREEN_WIDTH (SIZE * CELL_SIZE)
#define SCREEN_HEIGHT (SIZE * CELL_SIZE + 60) // اضافه کردن فضای دکمه

// مهره‌ها
const char* whitePieces[6] = {"♔","♕","♖","♗","♘","♙"};
const char* blackPieces[6] = {"♚","♛","♜","♝","♞","♟"};

// چیدمان اولیه
char initialBoard[8][8] = {
    {'r','n','b','q','k','b','n','r'},
    {'p','p','p','p','p','p','p','p'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'P','P','P','P','P','P','P','P'},
    {'R','N','B','Q','K','B','N','R'}
};

// وضعیت بازی
char board[8][8];
bool whiteTurn = true;
bool gameOver = false;
char winner = '.';

// انتخاب مهره
int selectedX = -1, selectedY = -1;

// بررسی داخل محدوده
bool inBounds(int x, int y) {
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

// بررسی حرکت قانونی مهره
bool isMoveLegal(char piece, int sx, int sy, int dx, int dy) {
    int dxAbs = dx - sx;
    int dyAbs = dy - sy;
    int adx = dxAbs > 0 ? dxAbs : -dxAbs;
    int ady = dyAbs > 0 ? dyAbs : -dyAbs;

    // جلوگیری از حرکت روی مهره خودی
    char target = board[dy][dx];
    if(target != '.') {
        if(piece >= 'A' && piece <= 'Z' && target >= 'A' && target <= 'Z') return false;
        if(piece >= 'a' && piece <= 'z' && target >= 'a' && target <= 'z') return false;
    }

    switch(piece){
    case 'R':
case 'r': {
    int dx0 = dx - sx;
    int dy0 = dy - sy;
    int adx = abs(dx0);
    int ady = abs(dy0);

    if(adx == 0 && ady == 0) return false; // هیچ حرکتی نکرده

    // حالت 1: حرکت فقط یک خانه قطری
    if(adx == 1 && ady == 1) return true;

    // اگر حرکت بیشتر از یک خانه قطری است → غیرقانونی
    if(adx == ady && adx > 1) return false;

    // مسیر باقی‌مانده باید افقی یا عمودی باشد
    int stepX = (dx0 != 0) ? dx0 / adx : 0;
    int stepY = (dy0 != 0) ? dy0 / ady : 0;

    if(stepX != 0 && stepY != 0) return false; // دوباره قطری نمی‌تواند برود

    // بررسی اینکه خانه‌ها خالی هستند
    int xCurr = sx, yCurr = sy;
    while(true) {
        xCurr += (stepX != 0) ? (stepX / abs(stepX)) : 0;
        yCurr += (stepY != 0) ? (stepY / abs(stepY)) : 0;
        if(xCurr == dx && yCurr == dy) break;
        if(board[yCurr][xCurr] != '.') return false;
    }

    return true;
}

        case 'N': case 'n':
            // حرکت L شکل
            if((adx==2 && ady==1) || (adx==1 && ady==2)) return true;
            // یا یک خانه در هر جهت
            if(adx<=1 && ady<=1) return true;
            return false;
        case 'B': case 'b':
            // حرکت فیل معمولی یا با پرش یک مهره
            if(adx == ady) {
                int stepX = (dx - sx) / adx;
                int stepY = (dy - sy) / ady;
                int obstacles = 0;
                for(int i=1;i<adx;i++){
                    int tx = sx + i*stepX;
                    int ty = sy + i*stepY;
                    if(board[ty][tx] != '.') obstacles++;
                }
                if(obstacles <= 1) return true;
            }
            return false;
        case 'Q': case 'q':
            {
                int dxAbs = dx - sx;
                int dyAbs = dy - sy;
                int adx = dxAbs > 0 ? dxAbs : -dxAbs;
                int ady = dyAbs > 0 ? dyAbs : -dyAbs;

              // حرکت شبیه اسب
               if((adx==2 && ady==1) || (adx==1 && ady==2)) return true;
 
             // حرکت معمولی وزیر (رخ + فیل)
              if(dx == sx || dy == sy || adx == ady) {
        int stepX = (dx - sx) ? ((dx - sx)/adx) : 0;
        int stepY = (dy - sy) ? ((dy - sy)/ady) : 0;
        int distance = (stepX != 0) ? adx : ady;

        for(int i = 1; i < distance; i++){
            if(board[sy + i*stepY][sx + i*stepX] != '.') return false;
        }
        return true;
    }

    // اگر نه L شکل است و نه حرکت خطی/قطری → غیرقانونی
    return false;
}
    case 'K': case 'k': {
    int dxAbs = dx - sx;
    int dyAbs = dy - sy;
    int adx = dxAbs > 0 ? dxAbs : -dxAbs;
    int ady = dyAbs > 0 ? dyAbs : -dyAbs;

    // شاه فقط 1 یا 2 خانه در هر جهت می‌تواند حرکت کند
    if(adx > 2 || ady > 2) return false;

    // حرکت باید افقی، عمودی یا قطری باشد
    if(adx != 0 && dyAbs != 0 && adx != ady) return false;

    // بررسی مسیر برای حرکت بیش از 1 خانه (نباید پرش کند)
    if(adx > 1 || ady > 1){
        int stepX = (dx - sx) / (adx ? adx : 1); // جهت حرکت افقی: -1،0،1
        int stepY = (dy - sy) / (ady ? ady : 1); // جهت حرکت عمودی: -1،0,1

        // همه خانه‌های بین شاه و مقصد باید خالی باشند
        for(int i=1; i<((stepX != 0) ? adx : ady); i++){
            if(board[sy + i*stepY][sx + i*stepX] != '.') return false;
        }
    }

    return true; // مسیر خالی یا حرکت یک خانه
}


       case 'P':
    // حرکت یک خانه جلو
    if(dx == sx && dy == sy - 1 && board[dy][dx] == '.')
        return true;

    // حرکت دو خانه جلو فقط در حرکت اول (ردیف 6) و مسیر خالی
    if(dx == sx && sy == 6 && dy == sy - 2 &&
       board[sy - 1][sx] == '.' && board[dy][dx] == '.')
        return true;

    // گرفتن مهره مورب یک خانه
    if(dy == sy - 1 && adx == 1 &&
       board[dy][dx] >= 'a' && board[dy][dx] <= 'z')
        return true;

    return false;

      case 'p':
    // حرکت یک خانه جلو
    if(dx == sx && dy == sy + 1 && board[dy][dx] == '.')
        return true;

    // حرکت دو خانه جلو فقط در حرکت اول (ردیف 1) و مسیر خالی
    if(dx == sx && sy == 1 && dy == sy + 2 &&
       board[sy + 1][sx] == '.' && board[dy][dx] == '.')
        return true;

    // گرفتن مهره مورب یک خانه
    if(dy == sy + 1 && adx == 1 &&
       board[dy][dx] >= 'A' && board[dy][dx] <= 'Z')
        return true;

    return false;

    }}

// آیا خانه (x,y) توسط مهره‌های حریف تهدید می‌شود؟
bool isSquareAttacked(int x, int y, bool byWhite) {
    for(int i=0;i<SIZE;i++){
        for(int j=0;j<SIZE;j++){
            char p = board[i][j];
            if(p=='.') continue;
            if(byWhite && !(p>='A' && p<='Z')) continue;
            if(!byWhite && !(p>='a' && p<='z')) continue;
            if(isMoveLegal(p, j, i, x, y)) return true;
        }
    }
    return false;
}

// بررسی چک‌مات بازیکن (white=true برای سفید)
bool isCheckmate(bool white) {
    int kx=-1, ky=-1;
    char king = white ? 'K' : 'k';
    for(int i=0;i<SIZE;i++){
        for(int j=0;j<SIZE;j++){
            if(board[i][j]==king){ kx=j; ky=i; break; }
        }
    }
    if(kx==-1) return false; // شاه حذف شده را نادیده می‌گیریم

    if(!isSquareAttacked(kx, ky, !white)) return false; // شاه چک نیست

    // بررسی همه حرکت‌های ممکن برای فرار
    for(int y=0;y<SIZE;y++){
        for(int x=0;x<SIZE;x++){
            char p = board[y][x];
            if(p=='.') continue;
            if(white && !(p>='A' && p<='Z')) continue;
            if(!white && !(p>='a' && p<='z')) continue;
            for(int dy=0;dy<SIZE;dy++){
                for(int dx=0;dx<SIZE;dx++){
                    if(isMoveLegal(p, x, y, dx, dy)){
                        char tmp = board[dy][dx];
                        board[dy][dx] = p;
                        board[y][x] = '.';
                        int kx2=kx, ky2=ky;
                        if(p==king){ kx2=dx; ky2=dy; }
                        bool stillInCheck = isSquareAttacked(kx2, ky2, !white);
                        board[y][x] = p;
                        board[dy][dx] = tmp;
                        if(!stillInCheck) return false; // حرکت قانونی برای فرار وجود دارد
                    }
                }
            }
        }
    }

    return true; // هیچ حرکت قانونی نیست و شاه چک است => چک‌مات
}
// آیا حرکت (sx,sy) -> (dx,dy) شاه را در کیش نگه می‌دارد؟
bool moveLeavesKingInCheck(int sx, int sy, int dx, int dy, bool whiteTurn) {
    char piece = board[sy][sx];
    char captured = board[dy][dx];

    board[dy][dx] = piece;
    board[sy][sx] = '.';

    int kx=-1, ky=-1;
    char king = whiteTurn ? 'K' : 'k';
    for(int y=0;y<SIZE;y++){
        for(int x=0;x<SIZE;x++){
            if(board[y][x]==king){ kx=x; ky=y; }
        }
    }

    bool inCheck = isSquareAttacked(kx, ky, !whiteTurn);

    board[sy][sx] = piece;
    board[dy][dx] = captured;

    return inCheck;
}

// هایلایت خانه های مجاز
void highlightMoves(int sx, int sy) {
    for(int y=0;y<SIZE;y++){
        for(int x=0;x<SIZE;x++){
            if(isMoveLegal(board[sy][sx], sx, sy, x, y)){
                DrawRectangle(x*CELL_SIZE, y*CELL_SIZE, CELL_SIZE, CELL_SIZE, (Color){0,255,0,150});
            }
        }
    }
}

// بررسی پایان بازی
bool checkGameOver() {
    bool whiteKing=false, blackKing=false;
    for(int i=0;i<SIZE;i++){
        for(int j=0;j<SIZE;j++){
            if(board[i][j]=='K') whiteKing=true;
            if(board[i][j]=='k') blackKing=true;
        }
    }
    if(!whiteKing) {winner='b'; return true;}
    if(!blackKing) {winner='w'; return true;}
    return false;
}

// ریست بازی
void resetGame() {
    for(int i=0;i<SIZE;i++)
        for(int j=0;j<SIZE;j++)
            board[i][j]=initialBoard[i][j];
    whiteTurn = true;
    gameOver=false;
    winner='.';
    selectedX=-1; selectedY=-1;
}

int main(void)
{   SetConfigFlags(FLAG_WINDOW_RESIZABLE); // اجازه تغییر اندازه و مینیمایز/ماکسیمایز توسط کاربر
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Chess");
    SetTargetFPS(60);

    // بارگذاری فونت
    int glyphs[] = {
        0x2654,0x2655,0x2656,0x2657,0x2658,0x2659,
        0x265A,0x265B,0x265C,0x265D,0x265E,0x265F
    };
    Font f = LoadFontEx("C:/Windows/Fonts/seguisym.ttf", 72, glyphs, 12);

    resetGame();

    while (!WindowShouldClose())
    {
        BeginDrawing();
       ClearBackground((Color){210,195,170,255}); // دور صفحه و بک گراند کلی کرمی متوسط

        // کشیدن خانه‌ها
        for(int i=0;i<SIZE;i++){
            for(int j=0;j<SIZE;j++){
               Color cellColor = ((i+j)%2==0)? (Color){210,195,170,255} : (Color){150,75,0,255};
                DrawRectangle(j*CELL_SIZE, i*CELL_SIZE, CELL_SIZE, CELL_SIZE, cellColor);
                // سایه موس
        Vector2 mp = GetMousePosition();
        int mouseX = mp.x / CELL_SIZE;
        int mouseY = mp.y / CELL_SIZE;
        if(mouseX == j && mouseY == i){
            DrawRectangle(j*CELL_SIZE, i*CELL_SIZE, CELL_SIZE, CELL_SIZE, (Color){0,0,0,60});
                }
            }
        }

        // هایلایت حرکت‌های مجاز
        if(selectedX != -1 && selectedY != -1)
            highlightMoves(selectedX, selectedY);

        // کشیدن مهره‌ها
        for(int i=0;i<SIZE;i++){
            for(int j=0;j<SIZE;j++){
                char p = board[i][j];
                if(p=='.') continue;

                const char* txt = "?";
                Color color = RAYWHITE;

                switch(p){
                    case 'K': txt = whitePieces[0]; color=RAYWHITE; break;
                    case 'Q': txt = whitePieces[1]; color=RAYWHITE; break;
                    case 'R': txt = whitePieces[2]; color=RAYWHITE; break;
                    case 'B': txt = whitePieces[3]; color=RAYWHITE; break;
                    case 'N': txt = whitePieces[4]; color=RAYWHITE; break;
                    case 'P': txt = whitePieces[5]; color=RAYWHITE; break;

                    case 'k': txt = blackPieces[0]; color=BLACK; break;
                    case 'q': txt = blackPieces[1]; color=BLACK; break;
                    case 'r': txt = blackPieces[2]; color=BLACK; break;
                    case 'b': txt = blackPieces[3]; color=BLACK; break;
                    case 'n': txt = blackPieces[4]; color=BLACK; break;
                    case 'p': txt = blackPieces[5]; color=BLACK; break;
                }

                Vector2 size = MeasureTextEx(f, txt, 72, 0);
                float x = j*CELL_SIZE + (CELL_SIZE - size.x)/2;
                float y = i*CELL_SIZE + (CELL_SIZE - size.y)/2;

                DrawTextEx(f, txt, (Vector2){x,y}, 72, 0, color);
            }
        }

        // دکمه ریست
        Rectangle resetButton = {SCREEN_WIDTH/2 - 50, SCREEN_HEIGHT-50, 100, 40};
        DrawRectangleRec(resetButton, (Color){139,69,19,255}); // بک‌گراند قهوه‌ای
        DrawText("RESET", resetButton.x+10, resetButton.y+5, 20, (Color){245,222,179,255}); // نوشته کرم

        if(!gameOver){
    // نمایش نوبت بازیکن فقط وقتی بازی تمام نشده
    const char* turnText = whiteTurn ? "White's Turn" : "Black's Turn";
    DrawText(turnText, 10, SCREEN_HEIGHT-50, 20, (Color){139,69,19,255});
} else {
    // نمایش اسم برنده همانجایی که قبلا نوبت بود
    const char* winText = (winner=='w') ? "White Wins!" : "Black Wins!";
    DrawText(winText, 10, SCREEN_HEIGHT-50, 20, RED);

    // همچنین می‌توانید پیام RESET را وسط صفحه یا هر جای دیگر بگذارید
    Rectangle resetButton = {SCREEN_WIDTH/2 - 50, SCREEN_HEIGHT-50, 100, 40};
    DrawRectangleRec(resetButton, (Color){139,69,19,255});
    DrawText("RESET", resetButton.x+10, resetButton.y+5, 20, (Color){245,222,179,255});
}


        EndDrawing();

        // تعامل با ماوس
        if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            Vector2 mp = GetMousePosition();
         // اگر بازی تمام شده، فقط اجازه کلیک روی دکمه RESET
         if(gameOver){
             Rectangle resetButton = {SCREEN_WIDTH/2 - 50, SCREEN_HEIGHT-50, 100, 40};
             if(CheckCollisionPointRec(mp, resetButton)){
              resetGame(); // ریست بازی
          }
             continue; // هیچ حرکت مهره‌ای انجام نشود
          }

            // کلیک روی ریست
            if(CheckCollisionPointRec(mp, resetButton)){
                resetGame();
                continue;
            }

            if(gameOver) continue;

            int x = mp.x / CELL_SIZE;
            int y = mp.y / CELL_SIZE;

            if(!inBounds(x,y)) continue;

            // انتخاب مهره
            if(selectedX==-1 && selectedY==-1){
                char p = board[y][x];
                if(p=='.') continue;
                if(whiteTurn && !(p>='A' && p<='Z')) continue;
                if(!whiteTurn && !(p>='a' && p<='z')) continue;
                selectedX = x; selectedY = y;
            }
            else {
    // حرکت مهره
if(isMoveLegal(board[selectedY][selectedX], selectedX, selectedY, x, y) &&
   !moveLeavesKingInCheck(selectedX, selectedY, x, y, whiteTurn)) {

    // انجام حرکت
    board[y][x] = board[selectedY][selectedX];
    board[selectedY][selectedX] = '.';
    selectedX = -1;
    selectedY = -1;

    // بررسی چک‌مات
    if(isCheckmate(whiteTurn)) {
        gameOver = true;
        winner = whiteTurn ? 'w' : 'b'; // بازیکنی که نوبت ندارد برنده است
    } else {
        whiteTurn = !whiteTurn;
    }

} else {
    // لغو انتخاب اگر حرکت غیرقانونی
    selectedX = -1;
    selectedY = -1;
}

}

        }
    }

    CloseWindow();
    return 0;
}
