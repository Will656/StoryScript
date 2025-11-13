#ifndef AST_H
#define AST_H

typedef enum {
    NODE_PROGRAM,
    NODE_SCENE,
    NODE_TEXT,
    NODE_CHOICE
} NodeType;

struct ASTNode;
struct SceneNode;
struct TextNode;
struct ChoiceNode;
struct ProgramNode;

typedef struct ASTNode {
    NodeType type;
} ASTNode;

typedef struct ProgramNode {
    NodeType type;
    struct SceneNode** scenes;
    int scene_count;
    int scene_capacity;
} ProgramNode;


typedef struct SceneNode {
    NodeType type;
    char* name;
    struct ASTNode** statements;
    int statement_count;
    int statement_capacity;
} SceneNode;


typedef struct TextNode {
    NodeType type;
    char* content;
} TextNode;


typedef struct ChoiceNode {
    NodeType type;
    char* text;
    char* target_scene;
} ChoiceNode;

ProgramNode* create_program();
SceneNode* create_scene(char* name, ASTNode** statements, int statement_count);
TextNode* create_text(char* content);
ChoiceNode* create_choice(char* text, char* target);
void add_scene(ProgramNode* program, SceneNode* scene);
char* ast_to_json(ProgramNode* program);
void free_ast(ProgramNode* program);

#endif 
