#include "lib/stdint.h"
#include "lib/string.h"
#include "lib/stddef.h"
#include "lib/memmap.h"

/**  カーネル用**/
#define CHUNK_SIZE  16
#define CHUNK_NUM   (KHEAP_SIZE / CHUNK_SIZE)

//static unsigned char heap[HEAP_SIZE];
static unsigned char *heap = (unsigned char *)KHEAP_ADDR;
static unsigned char used[CHUNK_NUM];

void kheap_init(void) {
    memset(used, 0, sizeof(used));
}

// n個連続した空きチャンク​ を見つけて、その開始インデックスを返す
static int find_free_chunks(int n) {
    int start = -1, count = 0;
    for (int i = 0; i < CHUNK_NUM; i++) {
        if (!used[i]) { // 空きの場合
            if (start == -1) start = i; // まだ数え始めてなければ、ここを先頭にする
            if (++count >= n) return start; // 連続数を1足して、n個に達したら終了
        } else {
            start = -1; // 連続が切れたらやり直し
            count = 0;
        }
    }
    return -1;
}

void *kmalloc(size_t size) {
    if (size == 0) return 0; // malloc(0)対策

    // 16byte単位で管理、1byteでもはみ出たら1チャンク余分に使う
    // 例 16byte=チャンク 17bute=2チャンク
    int need = (size + CHUNK_SIZE - 1) / CHUNK_SIZE; 
    int start = find_free_chunks(need); // need 個分連続して未使用​なチャンクを探して先頭チャンク番号を取得
    if (start < 0) return 0; // 見つからなければNULL
    for (int i = start; i < start + need; i++)used[i] = 1; // 使用中にする
    return heap + start * CHUNK_SIZE;
}

void kfree(void *ptr, size_t size) {
    if (!ptr) return; // free(NULL)対策
    int index = ((unsigned char *)ptr - heap) / CHUNK_SIZE; // ポインタ → チャンク番号への変換
    int need  = (size + CHUNK_SIZE - 1) / CHUNK_SIZE; // 解放するチャンク数を計算
    for (int i = index; i < index + need; i++)used[i] = 0; // フラグを未使用に戻す
}
/***********************/

// 0 = 空き, 1 = 使用中
static unsigned char uheap_state[UBLOCK_COUNT];

void uheap_init(void) {

    // 管理表を空きにする
    for (int i = 0; i < UBLOCK_COUNT; i++) {
        uheap_state[i] = 0;  // 全部空きにする
    }
    
    // ヒープ本体を0埋め
    memset((void*)UHEAP_START, 0, UKBLOCK_SIZE * UBLOCK_COUNT);
}

void* umalloc(size_t size) {
    (void)size;  // 今はsize無視(後から拡張)
    for (int i = 0; i < UBLOCK_COUNT; i++) {
        if (uheap_state[i] == 0) { // 空きの塊を発見
            uheap_state[i] = 1;  // 使用中にする
            return (void*)(UHEAP_START + (i * UKBLOCK_SIZE));
        }
    }
    return NULL;  // メモリ不足
}

// 渡されたアドレスが、何番目の塊かを計算して、その塊を空きにする
void ufree(void* ptr) { // 後から範囲外freeの例外を追加予定
    if (!ptr) return;
    unsigned int addr = (unsigned int)ptr;
    int block = (addr - UHEAP_START) / UKBLOCK_SIZE;
    uheap_state[block] = 0;  // 空きに戻す
}
