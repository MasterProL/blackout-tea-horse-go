#include "i18n.h"

static const char *const T[LANG_COUNT][S_COUNT] = {
    /* English */
    {
        "Tea-Horse Go",
        "Your move",
        "Illegal move",
        "passes",
        "captured",
        "Game over",
        "Winner",
        "Score",
        "Black",
        "White",
        "Neutral city",
        "Language: English",
        "Help: e5 move | pass | l language | m=atari | v legal | s score | u undo | h help | q quit",
        "Bad input, try again",
        "Cannot load scene file",
        "Turn",
        "Ply",
        "Captures",
        "Last",
        "-",
        "pass",
        "Commands: e5 move | pass | l language | m=atari | v legal | s score | u undo | h help | q quit",
        "Legal moves:",
        "Atari overlay",
        "On",
        "Off",
        "Atari",
        "Atari: none",
        "Goodbye.",
        "Quit",
        "End",
        "Two passes",
        "Capture/move limit",
        "Plies",
        "Game did not finish.",
        "Press Enter to continue...",
        "Draw",
        "Score est.",
        "Passes",
        "X black | O white | # city | ! atari | * last",
        "Quitting (not a pass).",
        "Undo",
        "Undo: restored previous position.",
        "Nothing to undo yet."
    },
    /* Russian */
    {
        "Чайно-конный Go",
        "Ваш ход",
        "Недопустимый ход",
        "пасует",
        "захвачено",
        "Игра окончена",
        "Победитель",
        "Счёт",
        "Чёрные",
        "Белые",
        "Нейтральный город",
        "Язык: русский",
        "Помощь: e5 ход | pass | l язык | m=atari | v ходы | s очки | u отмена | h помощь | q выход",
        "Неверный ввод, попробуйте снова",
        "Не удалось загрузить сцену",
        "Ход",
        "Ходов",
        "Захваты",
        "Последний",
        "-",
        "pass",
        "Команды: e5 ход | pass | l язык | m=atari | v ходы | s очки | u отмена | h помощь | q выход",
        "Допустимые ходы:",
        "Оверлей атаки",
        "Вкл",
        "Выкл",
        "Атака",
        "Атака: нет",
        "До свидания.",
        "Выход",
        "Конец",
        "Два паса",
        "Захват/лимит ходов",
        "Ходов",
        "Игра не завершена.",
        "Нажмите Enter для продолжения...",
        "Ничья",
        "Оценка счёта",
        "Ходы паса",
        "X чёрные | O белые | # город | ! атака | * последний ход",
        "Выход (не пас).",
        "Отменить",
        "Отмена: восстановлена предыдущая позиция.",
        "Пока нечего отменять."
    },
    /* Chinese */
    {
        "茶马围棋",
        "请落子",
        "非法着法",
        "弃权",
        "提子",
        "对局结束",
        "胜者",
        "得分",
        "黑方",
        "白方",
        "中立城市",
        "语言：中文",
        "帮助：e5 落子 | pass | l 语言 | m 打炮 | v 合法 | s 分数 | u 撤销 | h 帮助 | q 退出",
        "输入无效，请重试",
        "无法加载场景文件",
        "回合",
        "步数",
        "捕获",
        "最后",
        "无",
        "pass",
        "指令: e5 落子 | pass | l 语言 | m 打炮 | v 合法 | s 分数 | u 撤销 | h 帮助 | q 退出",
        "合法着法:",
        "提子覆盖层",
        "开",
        "关",
        "提子",
        "提子：无",
        "再见。",
        "退出",
        "结束",
        "两次停手",
        "捕获/步数上限",
        "步数",
        "对局未结束。",
        "按 Enter 继续...",
        "平局",
        "估算分数",
        "停手",
        "X 黑 | O 白 | # 城市 | ! 提子 | * 最后落子",
        "退出（不是弃权）。",
        "撤销",
        "已撤销：恢复上一局面。",
        "还没有可撤销的步骤。"
    }
};

static int g_lang = LANG_EN;

const char *tr(enum StrId id)
{
    if (id < 0 || id >= S_COUNT)
        return "";
    return T[g_lang][id];
}

void set_lang(int lang)
{
    if (lang >= 0 && lang < LANG_COUNT)
        g_lang = lang;
}

int get_lang(void)
{
    return g_lang;
}