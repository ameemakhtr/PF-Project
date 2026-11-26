#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_QUESTION_LENGTH 256
#define MAX_ANSWER_LENGTH 256
#define MAX_OPTION_LENGTH 256
#define MAX_OPTIONS 4
#define MAX_FILENAME_LENGTH 256
#define MAX_FEEDBACK_LENGTH 1000
#define MAX_USERNAME_LENGTH 256
#define MAX_CSV_LINE 2048

typedef struct {
    char question[MAX_QUESTION_LENGTH];
    char options[MAX_OPTIONS][MAX_OPTION_LENGTH];
    char answer[MAX_ANSWER_LENGTH];
} QuizQuestion;

static int g_silent_mode = 0;

static void trimWhitespace(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    size_t start = 0;
    while (s[start] && isspace((unsigned char)s[start])) {
        start++;
    }
    if (start > 0) {
        memmove(s, s + start, len - start + 1);
    }
}

static void setConsoleColors(int bg, int fg) {
#ifdef _WIN32
    if (!g_silent_mode) {
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)((bg << 4) | fg));
    }
#else
    (void)bg;
    (void)fg;
#endif
}

static void clearScreen(void) {
    if (g_silent_mode) return;
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

static void playAudio(const char *audioFilename) {
    if (g_silent_mode) return;
#ifdef _WIN32
    PlaySoundA(audioFilename, NULL, SND_FILENAME);
#else
    (void)audioFilename;
#endif
}

static int readLineSafe(char *buf, size_t size) {
    if (!fgets(buf, (int)size, stdin)) {
        return 0;
    }
    trimWhitespace(buf);
    return 1;
}

static int parseCsvLine(const char *line, char fields[6][MAX_OPTION_LENGTH]) {
    int col = 0;
    size_t pos = 0;
    int in_quotes = 0;

    for (size_t i = 0; line[i] != '\0'; i++) {
        char c = line[i];
        if (c == '"') {
            if (in_quotes && line[i + 1] == '"') {
                if (pos < MAX_OPTION_LENGTH - 1) {
                    fields[col][pos++] = '"';
                }
                i++;
            } else {
                in_quotes = !in_quotes;
            }
        } else if (c == ',' && !in_quotes) {
            fields[col][pos] = '\0';
            trimWhitespace(fields[col]);
            col++;
            if (col >= 6) {
                return 0;
            }
            pos = 0;
        } else if (c != '\r' && c != '\n') {
            if (pos < MAX_OPTION_LENGTH - 1) {
                fields[col][pos++] = c;
            }
        }
    }

    fields[col][pos] = '\0';
    trimWhitespace(fields[col]);
    return col == 5;
}

static FILE *openQuizFile(const char *filename, char *resolvedPath, size_t resolvedSize) {
    FILE *file = fopen(filename, "r");
    if (file != NULL) {
        snprintf(resolvedPath, resolvedSize, "%s", filename);
        return file;
    }

    snprintf(resolvedPath, resolvedSize, "Quiz Questions Files/%s", filename);
    return fopen(resolvedPath, "r");
}

static int loadQuestions(const char *filename, QuizQuestion **questions, int *numQuestions) {
    char resolvedPath[MAX_FILENAME_LENGTH * 2];
    FILE *file = openQuizFile(filename, resolvedPath, sizeof(resolvedPath));
    if (file == NULL) {
        perror("\nError opening quiz file");
        playAudio("Audio Files/error.wav");
        return 0;
    }

    char line[MAX_CSV_LINE];
    int capacity = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        trimWhitespace(line);
        if (line[0] != '\0') capacity++;
    }
    rewind(file);

    if (capacity == 0) {
        fprintf(stderr, "Quiz file '%s' is empty.\n", resolvedPath);
        fclose(file);
        return 0;
    }

    *questions = (QuizQuestion *)calloc((size_t)capacity, sizeof(QuizQuestion));
    if (*questions == NULL) {
        perror("Error allocating memory");
        playAudio("Audio Files/errorMemory.wav");
        fclose(file);
        return 0;
    }

    int loaded = 0;
    char fields[6][MAX_OPTION_LENGTH];
    while (fgets(line, sizeof(line), file) != NULL && loaded < capacity) {
        trimWhitespace(line);
        if (line[0] == '\0') continue;

        if (!parseCsvLine(line, fields)) {
            fprintf(stderr, "Malformed CSV row %d in '%s'.\n", loaded + 1, resolvedPath);
            playAudio("Audio Files/errorReading.wav");
            fclose(file);
            free(*questions);
            *questions = NULL;
            return 0;
        }

        snprintf((*questions)[loaded].question, MAX_QUESTION_LENGTH, "%s", fields[0]);
        for (int opt = 0; opt < MAX_OPTIONS; opt++) {
            snprintf((*questions)[loaded].options[opt], MAX_OPTION_LENGTH, "%s", fields[opt + 1]);
        }
        snprintf((*questions)[loaded].answer, MAX_ANSWER_LENGTH, "%s", fields[5]);
        loaded++;
    }

    fclose(file);
    *numQuestions = loaded;
    return loaded > 0;
}

static void runQuiz(const QuizQuestion *questions, int numQuestions, const char *userName, const char *filename) {
    int score = 0;
    char inputBuf[MAX_FEEDBACK_LENGTH];

    for (int i = 0; i < numQuestions; i++) {
        printf("\nQuestion %d: %s\n", i + 1, questions[i].question);
        playAudio("Audio Files/question.wav");

        for (int j = 0; j < MAX_OPTIONS; j++) {
            printf("%c) %s   ", 'A' + j, questions[i].options[j]);
        }
        playAudio("Audio Files/options.wav");
        printf("\n");

        printf("\nYour answer, %s (A/B/C/D): ", userName);
        playAudio("Audio Files/answer.wav");
        if (!readLineSafe(inputBuf, sizeof(inputBuf)) || inputBuf[0] == '\0') {
            printf("No input provided. Exiting quiz.\n");
            return;
        }

        int userIndex = toupper((unsigned char)inputBuf[0]) - 'A';
        if (userIndex >= 0 && userIndex < MAX_OPTIONS &&
            strcmp(questions[i].options[userIndex], questions[i].answer) == 0) {
            printf("Correct!");
            score++;
            playAudio("Audio Files/correct.wav");
        } else {
            printf("Incorrect. The correct answer is: %s", questions[i].answer);
            playAudio("Audio Files/incorrect.wav");
        }
        printf("\n");
    }

    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    printf("\nQuiz completed, %s. Your score: %d/%d\n\n", userName, score, numQuestions);
    playAudio("Audio Files/quizCompleted.wav");

    printf("Please provide feedback on the quiz: ");
    playAudio("Audio Files/feedback.wav");
    if (!readLineSafe(inputBuf, sizeof(inputBuf))) {
        snprintf(inputBuf, sizeof(inputBuf), "No feedback provided");
    }

    FILE *outputFile = fopen("quiz_results.txt", "a");
    if (outputFile != NULL) {
        fprintf(outputFile, "Name: %s, Filename: %s, Score: %d/%d, Feedback: %s\n",
                userName, filename, score, numQuestions, inputBuf);
        fclose(outputFile);
    } else {
        printf("Error opening or creating quiz_results.txt.\n");
    }
}

int main(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--silent") == 0) {
            g_silent_mode = 1;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [--silent]\n", argv[0]);
            printf("Available CSV decks inside 'Quiz Questions Files/': pfquiz.csv, crquiz.csv, ftquiz.csv, gkquiz.csv\n");
            return 0;
        }
    }

    char filename[MAX_FILENAME_LENGTH];
    char userName[MAX_USERNAME_LENGTH];
    char choice[32] = "Y";

    do {
        if (choice[0] == 'y' || choice[0] == 'Y') {
            setConsoleColors(7, 1);
            clearScreen();
        }

        printf("\t\t*****************************\n");
        printf("\t\t*\tINTELLECTOPIA\t    *\n");
        printf("\t\t*****************************");
        playAudio("Audio Files/intro.wav");

        printf("\n\nEnter your name: ");
        playAudio("Audio Files/userName.wav");
        if (!readLineSafe(userName, sizeof(userName)) || userName[0] == '\0') {
            snprintf(userName, sizeof(userName), "Player");
        }

        printf("Enter quiz CSV file (e.g., pfquiz.csv or Quiz Questions Files/pfquiz.csv): ");
        playAudio("Audio Files/fileName.wav");
        if (!readLineSafe(filename, sizeof(filename)) || filename[0] == '\0') {
            return 1;
        }
        printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");

        QuizQuestion *questions = NULL;
        int numQuestions = 0;

        if (loadQuestions(filename, &questions, &numQuestions)) {
            runQuiz(questions, numQuestions, userName, filename);
            free(questions);
        } else {
            printf("Failed to load questions. Exiting...\n");
            return 1;
        }

        printf("\nDo you want to play again? (Press Y/y): ");
        playAudio("Audio Files/playAgain.wav");
        if (!readLineSafe(choice, sizeof(choice))) {
            break;
        }
    } while (choice[0] == 'y' || choice[0] == 'Y');

    printf("\nThanks for playing, %s! Goodbye.\n", userName);
    playAudio("Audio Files/ending.wav");
    return 0;
}
