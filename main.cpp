#include "DxLib.h"
#include <math.h>

// 鍵盤情報を管理する構造体
struct KeyInfo {
    int inputKey;       // 対応するキーボード
    int soundHandle;    // 音源ハンドル
    int x1, y1, x2, y2; // 描画範囲
    bool isPressed;     // 現在押されているか（キーボード or マウス）
    bool prevPressed;   // 前フレームで押されていたか
};

// 矩形内クリック判定
bool CheckMouseHover(const KeyInfo& key, int mX, int mY) {
    return (mX >= key.x1 && mX <= key.x2 && mY >= key.y1 && mY <= key.y2);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    ChangeWindowMode(TRUE);
    SetGraphMode(800, 600, 32);
    if (DxLib_Init() == -1) return -1;

    // --- 1. 定数とリソース準備 ---
    const int W_COUNT = 8;
    const int B_COUNT = 5;
    const int START_X = 100;
    const int START_Y = 150;
    const int W_WIDTH = 60;
    const int W_HEIGHT = 300;
    const int B_WIDTH = 40;
    const int B_HEIGHT = 180;

    int whiteInputs[] = { KEY_INPUT_A, KEY_INPUT_S, KEY_INPUT_D, KEY_INPUT_F, KEY_INPUT_G, KEY_INPUT_H, KEY_INPUT_J, KEY_INPUT_K };
    int blackInputs[] = { KEY_INPUT_Q, KEY_INPUT_W, KEY_INPUT_E, KEY_INPUT_R, KEY_INPUT_T };
    int blackAtWhiteIndex[] = { 0, 1, 3, 4, 5 }; // どの白鍵の右側に黒鍵を置くか

    // 音源の読み込みと生成
    int sounds_W[W_COUNT];
    const char* w_files[] = { "maou_se_inst_piano2_1do.wav", "maou_se_inst_piano2_2re.wav", "maou_se_inst_piano2_3mi.wav", "maou_se_inst_piano2_4fa.wav", "maou_se_inst_piano2_5so.wav", "maou_se_inst_piano2_6ra.wav", "maou_se_inst_piano2_7si.wav", "maou_se_inst_piano1_8do.wav" };
    for (int i = 0; i < W_COUNT; i++) {
        sounds_W[i] = LoadSoundMem(w_files[i]);
    }

    // 黒鍵を「ド」の音から周波数計算で生成
    int sounds_B[B_COUNT];
    int baseFreq = GetFrequencySoundMem(sounds_W[0]);
    double semitoneRatios[] = { 1.05946, 1.18921, 1.41421, 1.58740, 1.78180 }; // C#, D#, F#, G#, A#

    for (int i = 0; i < B_COUNT; i++) {
        sounds_B[i] = DuplicateSoundMem(sounds_W[0]);
        SetFrequencySoundMem((int)(baseFreq * semitoneRatios[i]), sounds_B[i]);
    }

    KeyInfo whiteKeys[W_COUNT];
    KeyInfo blackKeys[B_COUNT];
    char keyStates[256];

    SetDrawScreen(DX_SCREEN_BACK);

    // --- 2. メインループ ---
    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen();
        GetHitKeyStateAll(keyStates);

        int mX, mY, mInput;
        GetMousePoint(&mX, &mY);
        mInput = GetMouseInput();
        bool isLeftClick = (mInput & MOUSE_INPUT_LEFT) != 0;

        // --- 2a. 状態更新と入力統合 ---

        // 白鍵の基本情報
        for (int i = 0; i < W_COUNT; i++) {
            whiteKeys[i].x1 = START_X + (i * W_WIDTH);
            whiteKeys[i].y1 = START_Y;
            whiteKeys[i].x2 = whiteKeys[i].x1 + W_WIDTH;
            whiteKeys[i].y2 = START_Y + W_HEIGHT;
            whiteKeys[i].inputKey = whiteInputs[i];
            whiteKeys[i].soundHandle = sounds_W[i];
            // キーボードまたはマウス判定
            whiteKeys[i].isPressed = (keyStates[whiteKeys[i].inputKey] == 1) || (isLeftClick && CheckMouseHover(whiteKeys[i], mX, mY));
        }

        // 黒鍵の基本情報（白鍵の情報を利用）
        bool blackHandled = false;
        for (int i = 0; i < B_COUNT; i++) {
            int refX = whiteKeys[blackAtWhiteIndex[i]].x2;
            blackKeys[i].x1 = refX - (B_WIDTH / 2);
            blackKeys[i].y1 = START_Y;
            blackKeys[i].x2 = blackKeys[i].x1 + B_WIDTH;
            blackKeys[i].y2 = START_Y + B_HEIGHT;
            blackKeys[i].inputKey = blackInputs[i];
            blackKeys[i].soundHandle = sounds_B[i];

            bool mouseOnBlack = isLeftClick && CheckMouseHover(blackKeys[i], mX, mY);
            blackKeys[i].isPressed = (keyStates[blackKeys[i].inputKey] == 1) || mouseOnBlack;

            if (mouseOnBlack) blackHandled = true; // 黒鍵がクリックされたら白鍵のクリックを無効化するフラグ
        }

        // マウス判定の排他処理（黒鍵を優先）
        if (blackHandled) {
            for (int i = 0; i < W_COUNT; i++) {
                // マウスでのみ押されている白鍵を解除（キーボード入力は維持）
                if (CheckMouseHover(whiteKeys[i], mX, mY) && (keyStates[whiteKeys[i].inputKey] == 0)) {
                    whiteKeys[i].isPressed = false;
                }
            }
        }

        // --- 2b. 発音処理 ---
        auto ProcessSound = [](KeyInfo& k) {
            if (k.isPressed && !k.prevPressed) {
                if (k.soundHandle != -1) {
                    StopSoundMem(k.soundHandle);
                    PlaySoundMem(k.soundHandle, DX_PLAYTYPE_BACK);
                }
            }
            k.prevPressed = k.isPressed; // 状態保存
            };

        for (int i = 0; i < W_COUNT; i++) ProcessSound(whiteKeys[i]);
        for (int i = 0; i < B_COUNT; i++) ProcessSound(blackKeys[i]);

        // --- 2c. 描画処理 ---
        for (int i = 0; i < W_COUNT; i++) {
            unsigned int color = whiteKeys[i].isPressed ? GetColor(200, 200, 200) : GetColor(255, 255, 255);
            DrawBox(whiteKeys[i].x1, whiteKeys[i].y1, whiteKeys[i].x2, whiteKeys[i].y2, color, TRUE);
            DrawBox(whiteKeys[i].x1, whiteKeys[i].y1, whiteKeys[i].x2, whiteKeys[i].y2, GetColor(0, 0, 0), FALSE);
        }
        for (int i = 0; i < B_COUNT; i++) {
            unsigned int color = blackKeys[i].isPressed ? GetColor(80, 80, 80) : GetColor(0, 0, 0);
            DrawBox(blackKeys[i].x1, blackKeys[i].y1, blackKeys[i].x2, blackKeys[i].y2, color, TRUE);
            DrawBox(blackKeys[i].x1, blackKeys[i].y1, blackKeys[i].x2, blackKeys[i].y2, GetColor(150, 150, 150), FALSE);
        }

        DrawString(10, 10, "Piano v1.0 - Keyboard(A-K, Q-T) or Mouse Click", GetColor(255, 255, 255));
        ScreenFlip();
    }

    DxLib_End();
    return 0;
}
