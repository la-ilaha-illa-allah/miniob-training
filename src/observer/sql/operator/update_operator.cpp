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
// Created by wangyunlai on 2022/6/27.
//

#include "common/log/log.h"
#include "sql/operator/update_operator.h"
#include "sql/parser/parse_defs.h"
#include "sql/expr/tuple.h"
#include "storage/record/record.h"
#include "storage/common/table.h"
#include "storage/trx/trx.h"
#include "sql/stmt/update_stmt.h"

RC UpdateOperator::open()
{
  if (children_.size() != 1) {
    LOG_WARN("update operator must has 1 child");
    return RC::INTERNAL;
  }

  Operator *child = children_[0];
  RC rc = child->open();
  if (rc != RC::SUCCESS) {
    LOG_WARN("failed to open child operator: %s", strrc(rc));
    return rc;
  }

  Table *table = update_stmt_->table();
  const char *attr_name = update_stmt_->attr_name();
  const Value &value = update_stmt_->value();
  const FieldMeta *field = table->table_meta().field(attr_name);
  if (nullptr == field) {
    LOG_WARN("field %s not found", attr_name);
    child->close();
    return RC::SCHEMA_FIELD_NOT_EXIST;
  }

  while (RC::SUCCESS == (rc = child->next())) {
    Tuple *tuple = child->current_tuple();
    if (nullptr == tuple) {
      LOG_WARN("failed to get current record: %s", strrc(rc));
      child->close();
      return rc;
    }

    RowTuple *row_tuple = static_cast<RowTuple *>(tuple);
    Record &record = row_tuple->record();

    // 检查值类型
    if (field->type() != value.type &&
        !(field->type() == DATES && value.type == CHARS)) {
      child->close();
      return RC::SCHEMA_FIELD_TYPE_MISMATCH;
    }

    // 删除旧索引
    rc = table->delete_entry_of_indexes(record.data(), record.rid(), false);
    if (rc != RC::SUCCESS) {
      child->close();
      return rc;
    }

    // 更新记录数据
    if (field->type() == DATES && value.type == CHARS) {
      int date_val;
      if (parse_date_string((const char *)value.data, &date_val) != 0) {
        child->close();
        return RC::SCHEMA_FIELD_TYPE_MISMATCH;
      }
      memcpy(record.data() + field->offset(), &date_val, sizeof(date_val));
    } else {
      memcpy(record.data() + field->offset(), value.data, field->len());
    }

    // 重新插入索引
    rc = table->insert_entry_of_indexes(record.data(), record.rid());
    if (rc != RC::SUCCESS) {
      child->close();
      return rc;
    }

    updated_count_++;
  }

  child->close();
  return RC::SUCCESS;
}

RC UpdateOperator::next()
{
  return RC::RECORD_EOF;
}

RC UpdateOperator::close()
{
  return RC::SUCCESS;
}
