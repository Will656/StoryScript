#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
ProgramNode* create_program() {
    ProgramNode* node = (ProgramNode*)malloc(sizeof(ProgramNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for ProgramNode\n");
        exit(1);
    }
    node->type = NODE_PROGRAM;
    node->scene_count = 0;
    node->scene_capacity = 10;
    node->scenes = (SceneNode**)malloc(sizeof(SceneNode*) * node->scene_capacity);
    if (!node->scenes) {
        fprintf(stderr, "Memory allocation failed for scenes\n");
        free(node);
        exit(1);
    }
    return node;
}

SceneNode* create_scene(char* name, ASTNode** statements, int statement_count) {
    SceneNode* node = (SceneNode*)malloc(sizeof(SceneNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for SceneNode\n");
        exit(1);
    }
    node->type = NODE_SCENE;
    node->name = strdup(name);
    if (!node->name) {
        fprintf(stderr, "Memory allocation failed for scene name\n");
        free(node);
        exit(1);
    }
    node->statement_count = statement_count;
    node->statement_capacity = statement_count > 0 ? statement_count : 10;
    node->statements = (ASTNode**)malloc(sizeof(ASTNode*) * node->statement_capacity);
    if (!node->statements) {
        fprintf(stderr, "Memory allocation failed for statements\n");
        free(node->name);
        free(node);
        exit(1);
    }
    if (statements) {
        for (int i = 0; i < statement_count && statements[i]; i++) {
            node->statements[i] = statements[i];
        }
        node->statement_count = statement_count;
    } else {
        node->statement_count = 0;
    }
    return node;
}

TextNode* create_text(char* content) {
    TextNode* node = (TextNode*)malloc(sizeof(TextNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for TextNode\n");
        exit(1);
    }
    node->type = NODE_TEXT;
    node->content = strdup(content);
    if (!node->content) {
        fprintf(stderr, "Memory allocation failed for text content\n");
        free(node);
        exit(1);
    }
    return node;
}

ChoiceNode* create_choice(char* text, char* target) {
    ChoiceNode* node = (ChoiceNode*)malloc(sizeof(ChoiceNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed for ChoiceNode\n");
        exit(1);
    }
    node->type = NODE_CHOICE;
    node->text = strdup(text);
    node->target_scene = strdup(target);
    if (!node->text || !node->target_scene) {
        fprintf(stderr, "Memory allocation failed for choice text or target\n");
        free(node->text);
        free(node->target_scene);
        free(node);
        exit(1);
    }
    return node;
}
void add_scene(ProgramNode* program, SceneNode* scene) {
    if (!program || !scene) return;
    if (program->scene_count >= program->scene_capacity) {
        program->scene_capacity *= 2;
        SceneNode** new_scenes = (SceneNode**)realloc(program->scenes,
                            sizeof(SceneNode*) * program->scene_capacity);
        if (!new_scenes) {
            fprintf(stderr, "Memory allocation failed for scenes realloc\n");
            exit(1);
        }
        program->scenes = new_scenes;
    }
    program->scenes[program->scene_count++] = scene;
}
char* escape_json_string(const char* str) {
    if (!str) return strdup("");

    size_t len = 0;
    const char* p = str;
    while (*p) {
        if (*p == '"' || *p == '\\' || *p == '\n' || *p == '\r' || *p == '\t')
            len += 2;
        else
            len++;
        p++;
    }

    char* result = (char*)malloc(len + 1);
    if (!result) {
        fprintf(stderr, "Memory allocation failed for JSON string\n");
        exit(1);
    }
    char* out = result;
    p = str;

    while (*p) {
        switch (*p) {
            case '"':  *out++ = '\\'; *out++ = '"'; break;
            case '\\': *out++ = '\\'; *out++ = '\\'; break;
            case '\n': *out++ = '\\'; *out++ = 'n'; break;
            case '\r': *out++ = '\\'; *out++ = 'r'; break;
            case '\t': *out++ = '\\'; *out++ = 't'; break;
            default:   *out++ = *p;
        }
        p++;
    }
    *out = '\0';
    return result;
}
char* ast_to_json(ProgramNode* program) {
    if (!program) return strdup("{}");

    size_t buffer_size = 1024;
    char* buffer = (char*)malloc(buffer_size);
    if (!buffer) {
        fprintf(stderr, "Memory allocation failed for JSON buffer\n");
        exit(1);
    }
    size_t pos = 0;

    #define ensure_space(n) \
        if (pos + (n) >= buffer_size) { \
            buffer_size *= 2; \
            char* new_buffer = (char*)realloc(buffer, buffer_size); \
            if (!new_buffer) { \
                fprintf(stderr, "Memory allocation failed for JSON buffer realloc\n"); \
                free(buffer); \
                exit(1); \
            } \
            buffer = new_buffer; \
        }

    #define append(str) do { \
        size_t l = strlen(str); \
        ensure_space(l + 1); \
        strcpy(buffer + pos, str); \
        pos += l; \
    } while (0)

    append("{\n  \"type\": \"program\",\n  \"scenes\": [\n");

    for (int i = 0; i < program->scene_count; i++) {
        SceneNode* scene = program->scenes[i];
        char* escaped_name = escape_json_string(scene->name ? scene->name : "");

        char temp[512];
        snprintf(temp, sizeof(temp),
                 "    {\n      \"type\": \"scene\",\n      \"name\": \"%s\",\n      \"statements\": [\n",
                 escaped_name);
        append(temp);
        free(escaped_name);

        for (int j = 0; j < scene->statement_count; j++) {
            ASTNode* stmt = scene->statements[j];
            if (!stmt) continue;

            switch (stmt->type) {
                case NODE_TEXT: {
                    TextNode* text = (TextNode*)stmt;
                    char* esc = escape_json_string(text->content ? text->content : "");
                    snprintf(temp, sizeof(temp),
                             "        {\"type\": \"text\", \"content\": \"%s\"}", esc);
                    append(temp);
                    free(esc);
                    break;
                }
                case NODE_CHOICE: {
                    ChoiceNode* choice = (ChoiceNode*)stmt;
                    char* esc_text = escape_json_string(choice->text ? choice->text : "");
                    char* esc_target = escape_json_string(choice->target_scene ? choice->target_scene : "");
                    snprintf(temp, sizeof(temp),
                             "        {\"type\": \"choice\", \"text\": \"%s\", \"target\": \"%s\"}",
                             esc_text, esc_target);
                    append(temp);
                    free(esc_text);
                    free(esc_target);
                    break;
                }
                default:
                    append("        {\"type\": \"unknown\"}");
                    break;
            }

            if (j < scene->statement_count - 1)
                append(",\n");
            else
                append("\n");
        }

        append("      ]\n    }");
        if (i < program->scene_count - 1)
            append(",\n");
        else
            append("\n");
    }

    append("  ]\n}\n");
    return buffer;
}
void free_ast(ProgramNode* program) {
    if (!program) return;

    for (int i = 0; i < program->scene_count; i++) {
        SceneNode* scene = program->scenes[i];
        if (!scene) continue;
        for (int j = 0; j < scene->statement_count; j++) {
            ASTNode* stmt = scene->statements[j];
            if (!stmt) continue;
            switch (stmt->type) {
                case NODE_TEXT:
                    free(((TextNode*)stmt)->content);
                    break;
                case NODE_CHOICE: {
                    ChoiceNode* c = (ChoiceNode*)stmt;
                    free(c->text);
                    free(c->target_scene);
                    break;
                }
                default: break;
            }
            free(stmt);
        }
        free(scene->statements);
        free(scene->name);
        free(scene);
    }

    free(program->scenes);
    free(program);
}
