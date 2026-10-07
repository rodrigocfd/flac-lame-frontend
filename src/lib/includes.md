# Includes

Hierarchy of include files:

```mermaid
flowchart BT
    arr --> base_ops
    com --> str
    file --> str
    str --> arr
    sys --> str
    ui_aux --> com
    ui_aux --> ui_wnd
    ui_ctrl --> ui_aux
    ui_wnd --> sys
```
