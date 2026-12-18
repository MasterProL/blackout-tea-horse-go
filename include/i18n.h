#ifndef I18N_H
#define I18N_H

enum StrId {
    S_TITLE = 0,
    S_YOUR_MOVE,
    S_ILLEGAL,
    S_PASS,
    S_CAPTURED,
    S_GAME_OVER,
    S_WINNER,
    S_SCORE,
    S_BLACK,
    S_WHITE,
    S_CITY,
    S_LANG_CHANGED,
    S_HELP,
    S_BAD_INPUT,
    S_SCENE_ERROR,
    S_TURN,
    S_PLY,
    S_CAPTURES_LABEL,
    S_LAST,
    S_NONE,
    S_PASS_TEXT,
    S_COMMANDS,
    S_LEGAL_MOVES,
    S_OVERLAY,
    S_ON,
    S_OFF,
    S_ATARI,
    S_ATARI_NONE,
    S_GOODBYE,
    S_QUIT,
    S_END,
    S_END_PASS,
    S_END_CAP,
    S_PLIES,
    S_INCOMPLETE,
    S_ENTER,
    S_DRAW,
    S_SCORE_EST,
    S_PASSES_LABEL,
    S_LEGEND,
    S_QUIT_MESSAGE,
    S_UNDO,
    S_UNDONE,
    S_NOTHING_TO_UNDO,
    S_COUNT
};

enum { LANG_EN = 0, LANG_RU = 1, LANG_ZH = 2, LANG_COUNT = 3 };

const char *tr(enum StrId id);
void set_lang(int lang);
int get_lang(void);

#endif
