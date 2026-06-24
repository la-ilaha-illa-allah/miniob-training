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
// Created by Wangyunlai on 2022/07/05.
//

#include "sql/expr/tuple.h"
#include "common/log/log.h"
#include "util/comparator.h"

RC FieldExpr::get_value(const Tuple &tuple, TupleCell &cell) const
{
  return tuple.find_cell(field_, cell);
}

RC ValueExpr::get_value(const Tuple &tuple, TupleCell & cell) const
{
  cell = tuple_cell_;
  return RC::SUCCESS;
}

RC ArithExpr::get_value(const Tuple &tuple, TupleCell &cell) const
{
  // unary minus
  if (right_ == nullptr && op_ == ArithOp::NEG && left_ != nullptr) {
    RC rc = left_->get_value(tuple, cell);
    if (rc != RC::SUCCESS) return rc;
    AttrType type = cell.attr_type();
    if (type == INTS) {
      int_result_ = -*(int *)cell.data();
      cell.set_data((char *)&int_result_);
    } else if (type == FLOATS) {
      float_result_ = -*(float *)cell.data();
      cell.set_type(FLOATS);
      cell.set_data((char *)&float_result_);
    } else {
      return RC::GENERIC_ERROR;
    }
    return RC::SUCCESS;
  }

  if (left_ == nullptr || right_ == nullptr) {
    return RC::GENERIC_ERROR;
  }

  TupleCell left_cell, right_cell;
  RC rc = left_->get_value(tuple, left_cell);
  if (rc != RC::SUCCESS) return rc;
  rc = right_->get_value(tuple, right_cell);
  if (rc != RC::SUCCESS) return rc;

  AttrType left_type = left_cell.attr_type();
  AttrType right_type = right_cell.attr_type();

  if (left_type == FLOATS || right_type == FLOATS) {
    float l = (left_type == INTS) ? (float)*(int *)left_cell.data() : *(float *)left_cell.data();
    float r = (right_type == INTS) ? (float)*(int *)right_cell.data() : *(float *)right_cell.data();
    switch (op_) {
      case ArithOp::ADD: float_result_ = l + r; break;
      case ArithOp::SUB: float_result_ = l - r; break;
      case ArithOp::MUL: float_result_ = l * r; break;
      case ArithOp::DIV:
        if (r == 0) return RC::GENERIC_ERROR;
        float_result_ = l / r;
        break;
      default: return RC::GENERIC_ERROR;
    }
    cell.set_type(FLOATS);
    cell.set_data((char *)&float_result_);
  } else if (left_type == INTS && right_type == INTS) {
    int l = *(int *)left_cell.data();
    int r = *(int *)right_cell.data();
    switch (op_) {
      case ArithOp::ADD: int_result_ = l + r; break;
      case ArithOp::SUB: int_result_ = l - r; break;
      case ArithOp::MUL: int_result_ = l * r; break;
      case ArithOp::DIV:
        if (r == 0) return RC::GENERIC_ERROR;
        int_result_ = l / r;
        break;
      default: return RC::GENERIC_ERROR;
    }
    cell.set_type(INTS);
    cell.set_data((char *)&int_result_);
  } else {
    return RC::GENERIC_ERROR;
  }

  return RC::SUCCESS;
}
