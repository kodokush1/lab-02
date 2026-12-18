#ifndef TIME_H
#define TIME_H

#define CURFEW_HOUR 2
#define HOURS_PER_DAY 24

struct Player;

typedef struct {
    int current_hour;
    int current_day;
} Time;

void print_current_time(Time *time);
void time_skip(Time *time, int hour_add);
void rest(Time *time, struct Player *player);
void time_menu(Time *time, struct Player *player);

#endif
