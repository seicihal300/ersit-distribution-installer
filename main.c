/*
 * Copyright (C) 2026 <SeicIHal300> 
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

// 写好了 操他妈的
#include <locale.h>
#include <ncursesw/curses.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

enum {
    COLOR_SCREEN = 1,
    COLOR_SHADOW,
    COLOR_DIALOG,
    COLOR_TITLE,
    COLOR_BORDER,
    COLOR_BUTTON_ACTIVE,
    COLOR_BUTTON_INACTIVE,
    COLOR_BUTTON_KEY_ACTIVE,
    COLOR_BUTTON_KEY_INACTIVE,
    COLOR_BUTTON_LABEL_ACTIVE,
    COLOR_BUTTON_LABEL_INACTIVE,
    COLOR_INPUTBOX,
    COLOR_POSITION_INDICATOR,
    COLOR_MENUBOX,
    COLOR_MENUBOX_BORDER,
    COLOR_ITEM,
    COLOR_ITEM_SELECTED,
    COLOR_TAG,
    COLOR_TAG_SELECTED,
    COLOR_TAG_KEY,
    COLOR_TAG_KEY_SELECTED,
    COLOR_CHECK,
    COLOR_CHECK_SELECTED,
    COLOR_UARROW,
    COLOR_DARROW,
    COLOR_COUNT
};

struct disk_device {
    char name[NAME_MAX + 1];
    char path[PATH_MAX];
};

static int color_enabled;
static chtype color_attributes[COLOR_COUNT];

static chtype color_attr(short pair, chtype monochrome)
{
    return color_enabled ? color_attributes[pair] : monochrome;
}

static int text_width(const wchar_t* text)
{
    int width = wcswidth(text, wcslen(text));

    return width < 0 ? 0 : width;
}

static int terminal_is_large_enough(void)
{
    return LINES >= 22 && COLS >= 68;
}

static int init_lxdialog_colors(void)
{
#define INIT_DLG_COLOR(pair, fg, bg, highlight) \
    do { \
        if (init_pair((pair), (fg), (bg)) == ERR) \
            return 0; \
        color_attributes[(pair)] = COLOR_PAIR(pair) | \
            ((highlight) ? A_BOLD : A_NORMAL); \
    } while (0)

    if (!has_colors() || start_color() == ERR) {
        return 0;
    }

    INIT_DLG_COLOR(COLOR_SCREEN, COLOR_CYAN, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_SHADOW, COLOR_BLACK, COLOR_BLACK, 1);
    INIT_DLG_COLOR(COLOR_DIALOG, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_TITLE, COLOR_BLUE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_BORDER, COLOR_WHITE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_BUTTON_ACTIVE, COLOR_WHITE, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_BUTTON_INACTIVE, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_BUTTON_KEY_ACTIVE, COLOR_YELLOW, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_BUTTON_KEY_INACTIVE, COLOR_RED, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_BUTTON_LABEL_ACTIVE, COLOR_WHITE, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_BUTTON_LABEL_INACTIVE, COLOR_BLACK, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_INPUTBOX, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_POSITION_INDICATOR, COLOR_BLUE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_MENUBOX, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_MENUBOX_BORDER, COLOR_WHITE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_ITEM, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_ITEM_SELECTED, COLOR_WHITE, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_TAG, COLOR_BLUE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_TAG_SELECTED, COLOR_YELLOW, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_TAG_KEY, COLOR_BLUE, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_TAG_KEY_SELECTED, COLOR_YELLOW, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_CHECK, COLOR_BLACK, COLOR_WHITE, 0);
    INIT_DLG_COLOR(COLOR_CHECK_SELECTED, COLOR_WHITE, COLOR_BLUE, 1);
    INIT_DLG_COLOR(COLOR_UARROW, COLOR_GREEN, COLOR_WHITE, 1);
    INIT_DLG_COLOR(COLOR_DARROW, COLOR_GREEN, COLOR_WHITE, 1);

#undef INIT_DLG_COLOR
    color_enabled = 1;
    return 1;
}

static WINDOW* create_dialog(void)
{
    int height = LINES - 4;
    int width = COLS - 4;
    WINDOW* window;

    if (height > 20) {
        height = 20;
    }
    if (width > 76) {
        width = 76;
    }

    window = newwin(height, width, (LINES - height) / 2,
        (COLS - width) / 2);
    if (window != NULL) {
        wbkgd(window, color_attr(COLOR_DIALOG, A_NORMAL));
        keypad(window, TRUE);
    }
    return window;
}

static int finish_program(WINDOW* dialog, int status)
{
    int clear_status;

    if (dialog != NULL) {
        delwin(dialog);
    }
    if (endwin() == ERR) {
        fputs("Unable to restore the terminal state.\n", stderr);
        status = EXIT_FAILURE;
    }

    clear_status = system("clear");
    if (clear_status == -1 || !WIFEXITED(clear_status) ||
        WEXITSTATUS(clear_status) != 0) {
        fputs("Unable to execute the clear command.\n", stderr);
        status = EXIT_FAILURE;
    }

    return status;
}

static void draw_background(void)
{
    wbkgd(stdscr, color_attr(COLOR_SCREEN, A_NORMAL));
    werase(stdscr);
    wattrset(stdscr, color_attr(COLOR_SCREEN, A_NORMAL));
    wnoutrefresh(stdscr);
}

static void draw_dialog_shadow(WINDOW *window)
{
    int y;
    int x;
    int height;
    int width;
    int i;

    if (!color_enabled) {
        return;
    }

    getbegyx(window, y, x);
    getmaxyx(window, height, width);
    wattrset(stdscr, color_attr(COLOR_SHADOW, A_BOLD));
    mvwhline(stdscr, y + height, x + 2, ' ', width);
    for (i = y + 1; i < y + height; ++i) {
        mvwaddch(stdscr, i, x + width, ' ');
        mvwaddch(stdscr, i, x + width + 1, ' ');
    }
    wnoutrefresh(stdscr);
}

static void draw_frame(WINDOW* window, const wchar_t* title)
{
    int columns;
    int title_x;
    int tw;

    columns = getmaxx(window);
    werase(window);

    wattrset(window, color_attr(COLOR_BORDER, A_BOLD));
    box(window, 0, 0);


    if (title && *title) {
        tw = text_width(title);
        title_x = (columns - (tw + 2)) / 2;
        if (title_x < 1) title_x = 1;

        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
        mvwaddwstr(window, 0, title_x, L" ");
        mvwaddwstr(window, 0, title_x + 1 + tw, L" ");

        wattrset(window, color_attr(COLOR_TITLE, A_BOLD));
        mvwaddwstr(window, 0, title_x + 1, title);
    }

    wattrset(window, A_NORMAL);
}

static void draw_button(WINDOW* window, int y, int x, const char* label,
    int selected)
{
    int key = 0;
    int i;
    short bracket_pair = selected ? COLOR_BUTTON_ACTIVE : COLOR_BUTTON_INACTIVE;
    short label_pair = selected ? COLOR_BUTTON_LABEL_ACTIVE
                                : COLOR_BUTTON_LABEL_INACTIVE;
    short key_pair = selected ? COLOR_BUTTON_KEY_ACTIVE
                              : COLOR_BUTTON_KEY_INACTIVE;

    while (label[key] != '\0' && !isalpha((unsigned char)label[key])) {
        ++key;
    }

    wattrset(window, color_attr(bracket_pair,
                                selected ? A_REVERSE : A_DIM));
    mvwaddch(window, y, x, '<');
    for (i = 0; label[i] != '\0'; ++i) {
        short pair = i == key ? key_pair : label_pair;
        chtype mono = selected ? A_REVERSE : (i == key ? A_BOLD : A_BOLD);

        wattrset(window, color_attr(pair, mono));
        mvwaddch(window, y, x + 1 + i, (unsigned char)label[i]);
    }
    wattrset(window, color_attr(bracket_pair,
                                selected ? A_REVERSE : A_DIM));
    mvwaddch(window, y, x + 1 + i, '>');
}

static void show_message(WINDOW* window, const wchar_t* title,
    const wchar_t* message)
{
    int rows;
    int columns;
    int message_x;

    getmaxyx(window, rows, columns);
    draw_background();
    draw_dialog_shadow(window);
    draw_frame(window, title);

    message_x = (columns - text_width(message)) / 2;
    wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
    mvwaddwstr(window, rows / 2, message_x, message);
    draw_button(window, rows - 2, (columns - 4) / 2, "OK", 1);
    wnoutrefresh(window);
    doupdate();
    (void)wgetch(window);
}

static void draw_wide_button(WINDOW* window, int y, int x,
    const wchar_t* label, int selected)
{
    size_t i;
    size_t key = 0;
    int cell_x = x + 1;
    short bracket_pair = selected ? COLOR_BUTTON_ACTIVE : COLOR_BUTTON_INACTIVE;
    short label_pair = selected ? COLOR_BUTTON_LABEL_ACTIVE
                                : COLOR_BUTTON_LABEL_INACTIVE;
    short key_pair = selected ? COLOR_BUTTON_KEY_ACTIVE
                              : COLOR_BUTTON_KEY_INACTIVE;

    while (label[key] != L'\0' && !iswalpha(label[key])) {
        ++key;
    }

    wattrset(window, color_attr(bracket_pair,
                                selected ? A_REVERSE : A_DIM));
    mvwaddch(window, y, x, '<');
    for (i = 0; label[i] != L'\0'; ++i) {
        short pair = i == key ? key_pair : label_pair;
        chtype mono = selected ? A_REVERSE : A_BOLD;
        wchar_t character[] = { label[i], L'\0' };
        int width = wcwidth(label[i]);

        wattrset(window, color_attr(pair, mono));
        mvwaddwstr(window, y, cell_x, character);
        if (width > 0) {
            cell_x += width;
        }
    }
    wattrset(window, color_attr(bracket_pair,
                                selected ? A_REVERSE : A_DIM));
    mvwaddch(window, y, cell_x, '>');
}

static int show_welcome(WINDOW* window)
{
    static const wchar_t* const labels[] = {
        L"Continue",
        L"Exit"
    };
    int rows;
    int columns;
    int selected = 0;
    int key;

    getmaxyx(window, rows, columns);
    for (;;) {
        int first_width = text_width(labels[0]);
        int x = (columns - first_width - text_width(labels[1]) - 8) / 2;

        draw_background();
        draw_dialog_shadow(window);
        draw_frame(window, L"Welcome to the Ersit Linux Installer");
        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
        mvwaddwstr(window, 5, 4, L"Welcome");
        mvwaddwstr(window, 7, 4,
            L"Welcome to the Ersit GNU/Linux installer.");
        mvwaddwstr(window, 9, 4,
            L"This is a example for installer. by SeicIHal300.");
        draw_wide_button(window, rows - 2, x, labels[0], selected == 0);
        draw_wide_button(window, rows - 2, x + first_width + 6,
                         labels[1], selected == 1);
        wnoutrefresh(window);
        doupdate();

        key = wgetch(window);
        switch (key) {
        case KEY_LEFT:
        case KEY_RIGHT:
        case KEY_UP:
        case KEY_DOWN:
        case '\t':
            selected = !selected;
            break;
        case 'c':
        case 'C':
            return 1;
        case '\n':
        case '\r':
        case KEY_ENTER:
        case ' ':
            return selected == 0;
        default:
            break;
        }
    }
}

static int show_license(WINDOW* window)
{
    static const wchar_t* const labels[] = {
        L"Agree",
        L"Disagree"
    };
    static const wchar_t* const license_lines[] = {
        L"                    GNU GENERAL PUBLIC LICENSE",
        L"Version 2, June 1991",
        L"",
        L"Copyright (C) 1989, 1991 Free Software Foundation, Inc.,",
        L"<https://fsf.org/>",
        L"Everyone is permitted to copy and distribute verbatim copies",
        L"of this license document, but changing it is not allowed.",
        L"",
        L"     Preamble",
        L"",
        L"The licenses for most software are designed to take away your",
        L"freedom to share and change it.  By contrast, the GNU General Public",
        L"License is intended to guarantee your freedom to share and change free",
        L"software--to make sure the software is free for all its users.  This",
        L"General Public License applies to most of the Free Software",
        L"Foundation's software and to any other program whose authors commit to",
        L"using it.  (Some other Free Software Foundation software is covered by",
        L"the GNU Lesser General Public License instead.)  You can apply it to",
        L"your programs, too.",
        L"",
        L"When we speak of free software, we are referring to freedom, not",
        L"price.  Our General Public Licenses are designed to make sure that you",
        L"have the freedom to distribute copies of free software (and charge for",
        L"this service if you wish), that you receive source code or can get it",
        L"if you want it, that you can change the software or use pieces of it",
        L"in new free programs; and that you know you can do these things.",
        L"",
        L"To protect your rights, we need to make restrictions that forbid",
        L"anyone to deny you these rights or to ask you to surrender the rights.",
        L"These restrictions translate to certain responsibilities for you if you",
        L"distribute copies of the software, or if you modify it.",
        L"",
        L"For example, if you distribute copies of such a program, whether",
        L"gratis or for a fee, you must give the recipients all the rights that",
        L"you have.  You must make sure that they, too, receive or can get the",
        L"source code.  And you must show them these terms so they know their",
        L"rights.",
        L"",
        L"We protect your rights with two steps: (1) copyright the software, and",
        L"(2) offer you this license which gives you legal permission to copy,",
        L"distribute and/or modify the software.",
        L"",
        L"Also, for each author's protection and ours, we want to make certain",
        L"that everyone understands that there is no warranty for this free",
        L"software.  If the software is modified by someone else and passed on, we",
        L"want its recipients to know that what they have is not the original, so",
        L"that any problems introduced by others will not reflect on the original",
        L"authors' reputations.",
        L"",
        L"Finally, any free program is threatened constantly by software",
        L"patents.  We wish to avoid the danger that redistributors of a free",
        L"program will individually obtain patent licenses, in effect making the",
        L"program proprietary.  To prevent this, we have made it clear that any",
        L"patent must be licensed for everyone's free use or not licensed at all.",
        L"",
        L"The precise terms and conditions for copying, distribution and",
        L"modification follow.",
        L"",
        L"GNU GENERAL PUBLIC LICENSE",
        L"TERMS AND CONDITIONS FOR COPYING, DISTRIBUTION AND MODIFICATION",
        L"",
        L"0. This License applies to any program or other work which contains",
        L"a notice placed by the copyright holder saying it may be distributed",
        L"under the terms of this General Public License.  The \"Program\", below,",
        L"refers to any such program or work, and a \"work based on the Program\"",
        L"means either the Program or any derivative work under copyright law:",
        L"that is to say, a work containing the Program or a portion of it,",
        L"either verbatim or with modifications and/or translated into another",
        L"language.  (Hereinafter, translation is included without limitation in",
        L"the term \"modification\".)  Each licensee is addressed as \"you\".",
        L"",
        L"Activities other than copying, distribution and modification are not",
        L"covered by this License; they are outside its scope.  The act of",
        L"running the Program is not restricted, and the output from the Program",
        L"is covered only if its contents constitute a work based on the",
        L"Program (independent of having been made by running the Program).",
        L"Whether that is true depends on what the Program does.",
        L"",
        L"1. You may copy and distribute verbatim copies of the Program's",
        L"source code as you receive it, in any medium, provided that you",
        L"conspicuously and appropriately publish on each copy an appropriate",
        L"copyright notice and disclaimer of warranty; keep intact all the",
        L"notices that refer to this License and to the absence of any warranty;",
        L"and give any other recipients of the Program a copy of this License",
        L"along with the Program.",
        L"",
        L"You may charge a fee for the physical act of transferring a copy, and",
        L"you may at your option offer warranty protection in exchange for a fee.",
        L"",
        L"2. You may modify your copy or copies of the Program or any portion",
        L"of it, thus forming a work based on the Program, and copy and",
        L"distribute such modifications or work under the terms of Section 1",
        L"above, provided that you also meet all of these conditions:",
        L"",
        L"a) You must cause the modified files to carry prominent notices",
        L"stating that you changed the files and the date of any change.",
        L"",
        L"b) You must cause any work that you distribute or publish, that in",
        L"whole or in part contains or is derived from the Program or any",
        L"part thereof, to be licensed as a whole at no charge to all third",
        L"parties under the terms of this License.",
        L"",
        L"c) If the modified program normally reads commands interactively",
        L"when run, you must cause it, when started running for such",
        L"interactive use in the most ordinary way, to print or display an",
        L"announcement including an appropriate copyright notice and a",
        L"notice that there is no warranty (or else, saying that you provide",
        L"a warranty) and that users may redistribute the program under",
        L"these conditions, and telling the user how to view a copy of this",
        L"License.  (Exception: if the Program itself is interactive but",
        L"does not normally print such an announcement, your work based on",
        L"the Program is not required to print an announcement.)",
        L"",
        L"These requirements apply to the modified work as a whole.  If",
        L"identifiable sections of that work are not derived from the Program,",
        L"and can be reasonably considered independent and separate works in",
        L"themselves, then this License, and its terms, do not apply to those",
        L"sections when you distribute them as separate works.  But when you",
        L"distribute the same sections as part of a whole which is a work based",
        L"on the Program, the distribution of the whole must be on the terms of",
        L"this License, whose permissions for other licensees extend to the",
        L"entire whole, and thus to each and every part regardless of who wrote it.",
        L"",
        L"Thus, it is not the intent of this section to claim rights or contest",
        L"your rights to work written entirely by you; rather, the intent is to",
        L"exercise the right to control the distribution of derivative or",
        L"collective works based on the Program.",
        L"",
        L"In addition, mere aggregation of another work not based on the Program",
        L"with the Program (or with a work based on the Program) on a volume of",
        L"a storage or distribution medium does not bring the other work under",
        L"the scope of this License.",
        L"",
        L"3. You may copy and distribute the Program (or a work based on it,",
        L"under Section 2) in object code or executable form under the terms of",
        L"Sections 1 and 2 above provided that you also do one of the following:",
        L"",
        L"a) Accompany it with the complete corresponding machine-readable",
        L"source code, which must be distributed under the terms of Sections",
        L"1 and 2 above on a medium customarily used for software interchange; or,",
        L"",
        L"b) Accompany it with a written offer, valid for at least three",
        L"years, to give any third party, for a charge no more than your",
        L"cost of physically performing source distribution, a complete",
        L"machine-readable copy of the corresponding source code, to be",
        L"distributed under the terms of Sections 1 and 2 above on a medium",
        L"customarily used for software interchange; or,",
        L"",
        L"c) Accompany it with the information you received as to the offer",
        L"to distribute corresponding source code.  (This alternative is",
        L"allowed only for noncommercial distribution and only if you",
        L"received the program in object code or executable form with such",
        L"an offer, in accord with Subsection b above.)",
        L"",
        L"The source code for a work means the preferred form of the work for",
        L"making modifications to it.  For an executable work, complete source",
        L"code means all the source code for all modules it contains, plus any",
        L"associated interface definition files, plus the scripts used to",
        L"control compilation and installation of the executable.  However, as a",
        L"special exception, the source code distributed need not include",
        L"anything that is normally distributed (in either source or binary",
        L"form) with the major components (compiler, kernel, and so on) of the",
        L"operating system on which the executable runs, unless that component",
        L"itself accompanies the executable.",
        L"",
        L"If distribution of executable or object code is made by offering",
        L"access to copy from a designated place, then offering equivalent",
        L"access to copy the source code from the same place counts as",
        L"distribution of the source code, even though third parties are not",
        L"compelled to copy the source along with the object code.",
        L"",
        L"4. You may not copy, modify, sublicense, or distribute the Program",
        L"except as expressly provided under this License.  Any attempt",
        L"otherwise to copy, modify, sublicense or distribute the Program is",
        L"void, and will automatically terminate your rights under this License.",
        L"However, parties who have received copies, or rights, from you under",
        L"this License will not have their licenses terminated so long as such",
        L"parties remain in full compliance.",
        L"",
        L"5. You are not required to accept this License, since you have not",
        L"signed it.  However, nothing else grants you permission to modify or",
        L"distribute the Program or its derivative works.  These actions are",
        L"prohibited by law if you do not accept this License.  Therefore, by",
        L"modifying or distributing the Program (or any work based on the",
        L"Program), you indicate your acceptance of this License to do so, and",
        L"all its terms and conditions for copying, distributing or modifying",
        L"the Program or works based on it.",
        L"",
        L"6. Each time you redistribute the Program (or any work based on the",
        L"Program), the recipient automatically receives a license from the",
        L"original licensor to copy, distribute or modify the Program subject to",
        L"these terms and conditions.  You may not impose any further",
        L"restrictions on the recipients' exercise of the rights granted herein.",
        L"You are not responsible for enforcing compliance by third parties to",
        L"this License.",
        L"",
        L"7. If, as a consequence of a court judgment or allegation of patent",
        L"infringement or for any other reason (not limited to patent issues),",
        L"conditions are imposed on you (whether by court order, agreement or",
        L"otherwise) that contradict the conditions of this License, they do not",
        L"excuse you from the conditions of this License.  If you cannot",
        L"distribute so as to satisfy simultaneously your obligations under this",
        L"License and any other pertinent obligations, then as a consequence you",
        L"may not distribute the Program at all.  For example, if a patent",
        L"license would not permit royalty-free redistribution of the Program by",
        L"all those who receive copies directly or indirectly through you, then",
        L"the only way you could satisfy both it and this License would be to",
        L"refrain entirely from distribution of the Program.",
        L"",
        L"If any portion of this section is held invalid or unenforceable under",
        L"any particular circumstance, the balance of the section is intended to",
        L"apply and the section as a whole is intended to apply in other",
        L"circumstances.",
        L"",
        L"It is not the purpose of this section to induce you to infringe any",
        L"patents or other property right claims or to contest validity of any",
        L"such claims; this section has the sole purpose of protecting the",
        L"integrity of the free software distribution system, which is",
        L"implemented by public license practices.  Many people have made",
        L"generous contributions to the wide range of software distributed",
        L"through that system in reliance on consistent application of that",
        L"system; it is up to the author/donor to decide if he or she is willing",
        L"to distribute software through any other system and a licensee cannot",
        L"impose that choice.",
        L"",
        L"This section is intended to make thoroughly clear what is believed to",
        L"be a consequence of the rest of this License.",
        L"",
        L"8. If the distribution and/or use of the Program is restricted in",
        L"certain countries either by patents or by copyrighted interfaces, the",
        L"original copyright holder who places the Program under this License",
        L"may add an explicit geographical distribution limitation excluding",
        L"those countries, so that distribution is permitted only in or among",
        L"countries not thus excluded.  In such case, this License incorporates",
        L"the limitation as if written in the body of this License.",
        L"",
        L"9. The Free Software Foundation may publish revised and/or new versions",
        L"of the General Public License from time to time.  Such new versions will",
        L"be similar in spirit to the present version, but may differ in detail to",
        L"address new problems or concerns.",
        L"    ",
        L"Each version is given a distinguishing version number.  If the Program",
        L"specifies a version number of this License which applies to it and \"any",
        L"later version\", you have the option of following the terms and conditions",
        L"either of that version or of any later version published by the Free",
        L"Software Foundation.  If the Program does not specify a version number of",
        L"this License, you may choose any version ever published by the Free Software",
        L"Foundation.",
        L"",
        L"10. If you wish to incorporate parts of the Program into other free",
        L"programs whose distribution conditions are different, write to the author",
        L"to ask for permission.  For software which is copyrighted by the Free",
        L"Software Foundation, write to the Free Software Foundation; we sometimes",
        L"make exceptions for this.  Our decision will be guided by the two goals",
        L"of preserving the free status of all derivatives of our free software and",
        L"of promoting the sharing and reuse of software generally.",
        L"",
        L"     NO WARRANTY",
        L"",
        L"11. BECAUSE THE PROGRAM IS LICENSED FREE OF CHARGE, THERE IS NO WARRANTY",
        L"FOR THE PROGRAM, TO THE EXTENT PERMITTED BY APPLICABLE LAW.  EXCEPT WHEN",
        L"OTHERWISE STATED IN WRITING THE COPYRIGHT HOLDERS AND/OR OTHER PARTIES",
        L"PROVIDE THE PROGRAM \"AS IS\" WITHOUT WARRANTY OF ANY KIND, EITHER EXPRESSED",
        L"OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF",
        L"MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.  THE ENTIRE RISK AS",
        L"TO THE QUALITY AND PERFORMANCE OF THE PROGRAM IS WITH YOU.  SHOULD THE",
        L"PROGRAM PROVE DEFECTIVE, YOU ASSUME THE COST OF ALL NECESSARY SERVICING,",
        L"REPAIR OR CORRECTION.",
        L"",
        L"12. IN NO EVENT UNLESS REQUIRED BY APPLICABLE LAW OR AGREED TO IN WRITING",
        L"WILL ANY COPYRIGHT HOLDER, OR ANY OTHER PARTY WHO MAY MODIFY AND/OR",
        L"REDISTRIBUTE THE PROGRAM AS PERMITTED ABOVE, BE LIABLE TO YOU FOR DAMAGES,",
        L"INCLUDING ANY GENERAL, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES ARISING",
        L"OUT OF THE USE OR INABILITY TO USE THE PROGRAM (INCLUDING BUT NOT LIMITED",
        L"TO LOSS OF DATA OR DATA BEING RENDERED INACCURATE OR LOSSES SUSTAINED BY",
        L"YOU OR THIRD PARTIES OR A FAILURE OF THE PROGRAM TO OPERATE WITH ANY OTHER",
        L"PROGRAMS), EVEN IF SUCH HOLDER OR OTHER PARTY HAS BEEN ADVISED OF THE",
        L"POSSIBILITY OF SUCH DAMAGES.",
        L"",
        L"END OF TERMS AND CONDITIONS",
        L"",
        L"How to Apply These Terms to Your New Programs",
        L"",
        L"If you develop a new program, and you want it to be of the greatest",
        L"possible use to the public, the best way to achieve this is to make it",
        L"free software which everyone can redistribute and change under these terms.",
        L"",
        L"To do so, attach the following notices to the program.  It is safest",
        L"to attach them to the start of each source file to most effectively",
        L"convey the exclusion of warranty; and each file should have at least",
        L"the \"copyright\" line and a pointer to where the full notice is found.",
        L"",
        L"<one line to give the program's name and a brief idea of what it does.>",
        L"Copyright (C) <year>  <name of author>",
        L"",
        L"This program is free software; you can redistribute it and/or modify",
        L"it under the terms of the GNU General Public License as published by",
        L"the Free Software Foundation; either version 2 of the License, or",
        L"(at your option) any later version.",
        L"",
        L"This program is distributed in the hope that it will be useful,",
        L"but WITHOUT ANY WARRANTY; without even the implied warranty of",
        L"MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the",
        L"GNU General Public License for more details.",
        L"",
        L"You should have received a copy of the GNU General Public License along",
        L"with this program; if not, see <https://www.gnu.org/licenses/>.",
        L"",
        L"Also add information on how to contact you by electronic and paper mail.",
        L"",
        L"If the program is interactive, make it output a short notice like this",
        L"when it starts in an interactive mode:",
        L"",
        L"Gnomovision version 69, Copyright (C) year name of author",
        L"Gnomovision comes with ABSOLUTELY NO WARRANTY; for details type `show w'.",
        L"This is free software, and you are welcome to redistribute it",
        L"under certain conditions; type `show c' for details.",
        L"",
        L"The hypothetical commands `show w' and `show c' should show the appropriate",
        L"parts of the General Public License.  Of course, the commands you use may",
        L"be called something other than `show w' and `show c'; they could even be",
        L"mouse-clicks or menu items--whatever suits your program.",
        L"",
        L"You should also get your employer (if you work as a programmer) or your",
        L"school, if any, to sign a \"copyright disclaimer\" for the program, if",
        L"necessary.  Here is a sample; alter the names:",
        L"",
        L"Yoyodyne, Inc., hereby disclaims all copyright interest in the program",
        L"`Gnomovision' (which makes passes at compilers) written by James Hacker.",
        L"",
        L"<signature of Moe Ghoul>, 1 April 1989",
        L"Moe Ghoul, President of Vice",
        L"",
        L"This General Public License does not permit incorporating your program into",
        L"proprietary programs.  If your program is a subroutine library, you may",
        L"consider it more useful to permit linking proprietary applications with the",
        L"library.  If this is what you want to do, use the GNU Lesser General",
        L"Public License instead of this License.",
    };
    const size_t license_line_count =
sizeof(license_lines) / sizeof(license_lines[0]);
    int rows;
    int columns;
    int first_width = text_width(labels[0]);
    int second_width = text_width(labels[1]);
    int selected = 1;
    size_t scroll = 0;
    int key;

    getmaxyx(window, rows, columns);
    for (;;) {
size_t visible = (size_t)(rows - 9);
size_t max_scroll = license_line_count > visible
                        ? license_line_count - visible : 0;
size_t page_count = (license_line_count + visible - 1) / visible;
size_t page = scroll == max_scroll && max_scroll > 0
                  ? page_count : scroll / visible + 1;
wchar_t page_status[64];
        int x = (columns - first_width - second_width - 8) / 2;
size_t i;

if (scroll > max_scroll) {
    scroll = max_scroll;
    page = scroll / visible + 1;
}
        draw_background();
        draw_dialog_shadow(window);
        draw_frame(window, L"License Agreement");
        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
for (i = 0; i < visible && scroll + i < license_line_count; ++i) {
    mvwaddwstr(window, 4 + (int)i, 4, license_lines[scroll + i]);
}
(void)swprintf(page_status,
               sizeof(page_status) / sizeof(page_status[0]),
               L"Page %zu/%zu  PgUp/PgDn: scroll",
               page, page_count);
wattrset(window, color_attr(COLOR_POSITION_INDICATOR, A_BOLD));
mvwaddwstr(window, rows - 4, 4, page_status);
        draw_wide_button(window, rows - 2, x, labels[0], selected == 0);
        draw_wide_button(window, rows - 2, x + first_width + 6,
            labels[1], selected == 1);
        wnoutrefresh(window);
        doupdate();

        key = wgetch(window);
        switch (key) {
        case KEY_LEFT:
        case KEY_RIGHT:
        case '\t':
            selected = !selected;
            break;
        case KEY_UP:
            if (scroll > 0) {
                --scroll;
            }
            break;
        case KEY_DOWN:
            if (scroll < max_scroll) {
                ++scroll;
            }
            break;
        case KEY_NPAGE:
            if (scroll < max_scroll) {
                scroll = scroll + visible < max_scroll
                             ? scroll + visible : max_scroll;
            }
            break;
        case KEY_PPAGE:
            scroll = scroll > visible ? scroll - visible : 0;
            break;
        case 'a':
        case 'A':
            return 1;
        case 'd':
        case 'D':
        case 'n':
        case 'N':
            return 0;
        case '\n':
        case '\r':
        case KEY_ENTER:
        case ' ':
            return selected == 0;
        default:
            break;
        }
    }
}

static int is_disk_name(const char *name)
{
    const unsigned char *p;

    if (strncmp(name, "sd", 2) == 0) {
        p = (const unsigned char *)name + 2;
        if (!isalpha(*p)) {
            return 0;
        }
        for (; *p != '\0'; ++p) {
            if (!islower(*p)) {
                return 0;
            }
        }
        return 1;
    }

    if (strncmp(name, "nvme", 4) != 0) {
        return 0;
    }

    p = (const unsigned char *)name + 4;
    if (!isdigit(*p)) {
        return 0;
    }
    while (isdigit(*p)) {
        ++p;
    }
    if (*p++ != 'n' || !isdigit(*p)) {
        return 0;
    }
    while (isdigit(*p)) {
        ++p;
    }
    return *p == '\0';
}

static int compare_disks(const void *left, const void *right)
{
    const struct disk_device *a = left;
    const struct disk_device *b = right;

    return strcmp(a->name, b->name);
}

static int load_disks(struct disk_device **disks, size_t *count)
{
    DIR *directory = opendir("/sys/block");
    struct dirent *entry;
    int saved_error = 0;

    *disks = NULL;
    *count = 0;
    if (directory == NULL) {
        return -1;
    }

    for (;;) {
        char path[PATH_MAX];
        struct stat info;
        struct disk_device *resized;

        errno = 0;
        entry = readdir(directory);
        if (entry == NULL) {
            if (errno != 0) {
                saved_error = errno;
            }
            break;
        }
        if (!is_disk_name(entry->d_name)) {
            continue;
        }
        if (snprintf(path, sizeof(path), "/dev/%s", entry->d_name) >=
            (int)sizeof(path)) {
            continue;
        }
        if (stat(path, &info) != 0 || !S_ISBLK(info.st_mode)) {
            continue;
        }

        resized = realloc(*disks, (*count + 1) * sizeof(**disks));
        if (resized == NULL) {
            saved_error = ENOMEM;
            break;
        }
        *disks = resized;
        snprintf((*disks)[*count].name, sizeof((*disks)[*count].name),
                 "%s", entry->d_name);
        snprintf((*disks)[*count].path, sizeof((*disks)[*count].path),
                 "%s", path);
        ++*count;
    }
    if (closedir(directory) != 0 && saved_error == 0) {
        saved_error = errno;
    }

    if (saved_error != 0) {
        free(*disks);
        *disks = NULL;
        *count = 0;
        errno = saved_error;
        return -1;
    }

    if (*count > 1) {
        qsort(*disks, *count, sizeof(**disks), compare_disks);
    }
    return 0;
}

static int confirm_disk(WINDOW *window, const struct disk_device *disk)
{
    int rows;
    int columns;
    int selected = 1;
    int key;

    getmaxyx(window, rows, columns);
    for (;;) {
        int x = (columns - 13) / 2;

        draw_background();
        draw_dialog_shadow(window);
        draw_frame(window, L"Confirm Disk");
        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
        mvwaddwstr(window, rows / 2 - 3, 4,
                   L"Did you choose this hard drive: ");
        wattrset(window, color_attr(COLOR_ITEM_SELECTED, A_BOLD));
        mvwaddstr(window, rows / 2 - 1, 4, disk->path);
        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
        mvwaddwstr(window, rows / 2 + 1, 4,
                   L"Partition changes can destroy data on this disk.");
        draw_button(window, rows - 2, x, "Yes", selected == 0);
        draw_button(window, rows - 2, x + 9, "No", selected == 1);
        wnoutrefresh(window);
        doupdate();

        key = wgetch(window);
        switch (key) {
        case KEY_LEFT:
        case KEY_RIGHT:
        case '\t':
            selected = !selected;
            break;
        case 'y':
        case 'Y':
            return 1;
        case 'n':
        case 'N':
            return 0;
        case '\n':
        case '\r':
        case KEY_ENTER:
        case ' ':
            return selected == 0;
        default:
            break;
        }
    }
}

static int run_cfdisk(WINDOW *window, const struct disk_device *disk)
{
    pid_t child;
    int status;
    pid_t waited;

    if (endwin() == ERR) {
        fputs("Unable to restore the terminal before starting cfdisk.\n",
              stderr);
    }

    child = fork();
    if (child < 0) {
        (void)reset_prog_mode();
        clearok(stdscr, TRUE);
        (void)refresh();
        keypad(window, TRUE);
        show_message(window, L"Error", L"Unable to start cfdisk.");
        return -1;
    }

    if (child == 0) {
        execlp("cfdisk", "cfdisk", disk->path, (char *)NULL);
        perror("Unable to execute cfdisk");
        _exit(127);
    }

    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);

    if (reset_prog_mode() == ERR) {
        endwin();
        fputs("Unable to restore the installer terminal mode.\n", stderr);
        return -1;
    }
    clearok(stdscr, TRUE);
    (void)refresh();
    keypad(window, TRUE);

    if (waited < 0) {
        show_message(window, L"Error", L"Failed while waiting for cfdisk.");
        return -1;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        show_message(window, L"Partitioning Complete",
                     L"cfdisk has finished.");
        return 0;
    }
    if (WIFEXITED(status)) {
        wchar_t message[96];
        (void)swprintf(message, sizeof(message) / sizeof(message[0]),
                       L"cfdisk exited with status %d.", WEXITSTATUS(status));
        show_message(window, L"Install Failed", message);
        return -1;
    }

    show_message(window, L"Install Failed",
                 L"cfdisk ended without a normal exit.");
    return -1;
}

static void select_disk_and_run_cfdisk(WINDOW *window)
{
    struct disk_device *disks;
    size_t count;
    size_t selected = 0;
    size_t scroll = 0;
    int rows;
    int columns;

    if (load_disks(&disks, &count) != 0) {
        show_message(window, L"Install Failed",
                     L"Unable to read the system block-device list.");
        return;
    }
    if (count == 0) {
        show_message(window, L"Install Failed",
                     L"No /dev/sdX or /dev/nvme... disks were found.");
        free(disks);
        return;
    }

    getmaxyx(window, rows, columns);
    for (;;) {
        size_t visible = (size_t)(rows - 10);
        size_t i;
        int key;

        if (visible > count) {
            visible = count;
        }
        if (selected < scroll) {
            scroll = selected;
        } else if (selected >= scroll + visible) {
            scroll = selected - visible + 1;
        }

        draw_background();
        draw_dialog_shadow(window);
        draw_frame(window, L"Select Installation Disk");
        wattrset(window, color_attr(COLOR_DIALOG, A_NORMAL));
        mvwaddwstr(window, 3, 4,
                   L"Select a installation disk");

        for (i = 0; i < visible; ++i) {
            size_t index = scroll + i;
            chtype attr = color_attr(index == selected
                                         ? COLOR_ITEM_SELECTED : COLOR_ITEM,
                                     index == selected
                                         ? A_REVERSE : A_NORMAL);

            wattrset(window, attr);
            mvwhline(window, 5 + (int)i, 3, ' ', columns - 6);
            mvwaddstr(window, 5 + (int)i, 5, disks[index].path);
        }

        wattrset(window, color_attr(COLOR_POSITION_INDICATOR, A_BOLD));
        mvwaddwstr(window, rows - 5, 4,
                   L"WARNING: Check for errors before confirming.");
        draw_button(window, rows - 2, (columns - 11) / 2, "Select", 1);
        wnoutrefresh(window);
        doupdate();

        key = wgetch(window);
        switch (key) {
        case KEY_UP:
            if (selected > 0) {
                --selected;
            }
            break;
        case KEY_DOWN:
            if (selected + 1 < count) {
                ++selected;
            }
            break;
        case KEY_PPAGE:
            selected = selected > visible ? selected - visible : 0;
            break;
        case KEY_NPAGE:
            selected = selected + visible < count
                           ? selected + visible : count - 1;
            break;
        case '\n':
        case '\r':
        case KEY_ENTER:
        case ' ':
            if (confirm_disk(window, &disks[selected])) {
                (void)run_cfdisk(window, &disks[selected]);
                free(disks);
                return;
            }
            break;
        default:
            break;
        }
    }
}

static int configure_terminfo(void)
{
    static const char* const directories[] = {
        "/usr/share/terminfo",
        "/lib/terminfo",
        "/usr/lib/terminfo"
    };
    const char* terminfo = getenv("TERMINFO");
    const char* terminfo_dirs = getenv("TERMINFO_DIRS");
    size_t i;

    if ((terminfo != NULL && *terminfo != '\0') ||
        (terminfo_dirs != NULL && *terminfo_dirs != '\0')) {
        return 0;
    }

    for (i = 0; i < sizeof(directories) / sizeof(directories[0]); ++i) {
        if (access(directories[i], R_OK | X_OK) == 0) {
            if (setenv("TERMINFO", directories[i], 1) != 0) {
                perror("Unable to set TERMINFO");
                return -1;
            }
            return 0;
        }
    }

    return 0;
}

int main(void)
{
    WINDOW* dialog;

    if (configure_terminfo() != 0) {
        return EXIT_FAILURE;
    }

    if (setlocale(LC_ALL, "") == NULL) {
        fputs("Unable to initialize the system locale; text may not display correctly.\n",
            stderr);
        return EXIT_FAILURE;
    }

    if (initscr() == NULL) {
        fputs("Unable to initialize the ncurses terminal.\n", stderr);
        return EXIT_FAILURE;
    }

    cbreak();
    noecho();
    (void)curs_set(0);

    if (!terminal_is_large_enough()) {
        fputs("Terminal is too small. Resize it to at least 68 columns by 22 rows and try again.\n",
            stderr);
        return finish_program(NULL, EXIT_FAILURE);
    }

    keypad(stdscr, TRUE);
    (void)init_lxdialog_colors();

    dialog = create_dialog();
    if (dialog == NULL) {
        fputs("Unable to create the installer dialog.\n", stderr);
        return finish_program(NULL, EXIT_FAILURE);
    }

    if (!show_welcome(dialog)) {
        return finish_program(dialog, EXIT_SUCCESS);
    }

    if (!show_license(dialog)) {
        return finish_program(dialog, EXIT_SUCCESS);
    }

    select_disk_and_run_cfdisk(dialog);
    return finish_program(dialog, EXIT_SUCCESS);
}
