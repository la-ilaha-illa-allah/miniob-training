/* Copyright (c) 2021 Xie Meiyi(xiemeiyi@hust.edu.cn) and OceanBase and/or its affiliates. All rights reserved.
miniob is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

//
// Created by Wangyunlai on 2022/5/22.
//

#include "sql/stmt/update_stmt.h"
#include "sql/stmt/filter_stmt.h"
#include "storage/common/db.h"

UpdateStmt::UpdateStmt(Table *table, const char *attr_name, const Value *value,
    FilterStmt *filter_stmt)
  : table_(table), attr_name_(strdup(attr_name)), filter_stmt_(filter_stmt)
{
  if (value != nullptr) {
    values_ = *value;
  }
}

UpdateStmt::~UpdateStmt()
{
  if (attr_name_ != nullptr) {
    free(attr_name_);
    attr_name_ = nullptr;
  }
  if (filter_stmt_ != nullptr) {
    delete filter_stmt_;
    filter_stmt_ = nullptr;
  }
}

RC UpdateStmt::create(Db *db, const Updates &update, Stmt *&stmt)
{
  // 查找表
  Table *table = db->find_table(update.relation_name);
  if (nullptr == table) {
    LOG_WARN("Table %s not found", update.relation_name);
    return RC::SCHEMA_TABLE_NOT_EXIST;
  }

  // 检查更新的字段是否存在
  const FieldMeta *field = table->table_meta().field(update.attribute_name);
  if (nullptr == field) {
    LOG_WARN("Field %s not found in table %s", update.attribute_name, update.relation_name);
    return RC::SCHEMA_FIELD_NOT_EXIST;
  }

  // 构建过滤条件
  FilterStmt *filter_stmt = nullptr;
  RC rc = FilterStmt::create(db, table, nullptr,
      update.conditions, update.condition_num, filter_stmt);
  if (rc != RC::SUCCESS) {
    LOG_WARN("Failed to create filter stmt for update");
    return rc;
  }

  stmt = new UpdateStmt(table, update.attribute_name, &update.value, filter_stmt);
  return RC::SUCCESS;
}
