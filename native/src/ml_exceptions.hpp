#pragma once
#include <optional>
#include <string_view>
// Message text from bin/Lib/MLExceptions.pas. Keep the source declaration spelling.
namespace abc {
struct MLMessage {std::string_view name;std::u16string_view text;};
inline constexpr MLMessage ml_messages[]{
    {"er_dim_mismatch",u"Размерности не совпадают: {0} и {1}!!Dimension mismatch: {0} and {1}"},
    {"er_to_vector_non_numeric",u"ToVector: столбец \"{0}\" содержит нечисловые или NA значения!!ToVector: column \"{0}\" contains non-numeric or NA values"},
    {"er_labels_not_integer",u"Метки классов должны быть целыми числами!!Class labels must be integers"},
    {"er_param_values_empty",u"Список paramValues пуст!!paramValues is empty"},
    {"er_empty_dataset",u"Набор данных пуст!!Dataset is empty"},
    {"er_lambda_negative",u"Параметр lambda должен быть >= 0!!Lambda parameter must be >= 0"},
    {"er_fit_not_called",u"Метод Fit() не вызван!!Fit() must be called first"},
    {"er_model_null",u"Модель не может быть nil!!Model cannot be nil"},
    {"er_selectkbest_k_invalid",u"Параметр k в SelectKBest должен быть >= 1. Передано: {0}.!!SelectKBest parameter k must be >= 1. Given: {0}."},
    {"er_arg_null",u"Аргумент {0} равен nil!!Argument {0} is null"},
    {"er_empty_data",u"Пустой набор данных для {0}!!Empty dataset for {0}"},
    {"er_column_not_found",u"В DataFrame отсутствует столбец \"{0}\"!!DataFrame does not contain column \"{0}\""},
    {"er_not_implemented",u"Метод {0} не реализован!!Method {0} is not implemented"},
    {"er_x_null",u"X не может быть nil!!X cannot be nil"},
    {"er_y_null",u"y не может быть nil!!y cannot be nil"},
    {"er_xy_size_mismatch",u"Размеры X и y не совпадают: X={0}, y={1}!!X and y size mismatch: X={0}, y={1}"},
    {"er_feature_count_mismatch",u"Число признаков не совпадает: {0} и {1}!!Feature count mismatch: {0}, {1}"},
    {"er_nan_in_x",u"X содержит NaN (пропуски)!!X contains NaN"},
    {"er_nan_in_y",u"y содержит NaN (пропуски)!!y contains NaN"},
    {"er_training_data_contains_nan",u"Обучающие данные содержат NaN. Обработайте пропуски до вызова Fit.!!Training data contains NaN. Please handle missing values before calling Fit."},
    {"er_training_data_contains_inf",u"Обучающие данные содержат Infinity. Проверьте данные на выбросы.!!Training data contains Infinity. Please check for extreme values."},
    {"er_prediction_data_contains_nan",u"Данные для предсказания содержат NaN. Обработайте пропуски до вызова Predict.!!Prediction data contains NaN. Please handle missing values before calling Predict."},
    {"er_prediction_data_contains_inf",u"Данные для предсказания содержат Infinity. Проверьте данные на выбросы.!!Prediction data contains Infinity. Please check for extreme values."},
    {"er_model_not_fitted",u"Модель \"{0}\" не обучена. Сначала вызовите Fit()!!Model \"{0}\" is not fitted. Call Fit() first"},
    {"er_test_ratio_invalid",u"Параметр testRatio должен быть в интервале (0,1), получено {0}!!Parameter testRatio must be in (0,1), got {0}"},
    {"er_predict_not_supported",u"Модель не поддерживает операцию Predict!!Model does not support Predict operation"},
    {"er_image_width_gt_zero",u"Image: ширина должна быть > 0!!Image: width must be > 0"},
    {"er_image_height_gt_zero",u"Image: высота должна быть > 0!!Image: height must be > 0"},
    {"er_image_values_length",u"Image: длина values должна быть {0}!!Image: values length must be {0}"},
    {"er_imagegrid_startrow_non_negative",u"ImageGrid: startRow должен быть >= 0!!ImageGrid: startRow must be >= 0"},
    {"er_imagegrid_count_gt_zero",u"ImageGrid: count должен быть > 0!!ImageGrid: count must be > 0"},
    {"er_imagegrid_cols_gt_zero",u"ImageGrid: cols должен быть > 0!!ImageGrid: cols must be > 0"},
    {"er_imagegrid_spacing_non_negative",u"ImageGrid: spacing должен быть >= 0!!ImageGrid: spacing must be >= 0"},
    {"er_imagegrid_row_range",u"ImageGrid: startRow + count должно быть <= X.RowCount!!ImageGrid: startRow + count must be <= X.RowCount"},
    {"er_imagegrid_colcount",u"ImageGrid: число столбцов X должно быть равно width * height!!ImageGrid: X.ColCount must be width * height"},
    {"er_image_values_finite",u"{0}: значения изображения должны быть конечными!!{0}: image values must be finite"},
    {"er_image_grayscale_only",u"Image: пока поддерживаются только grayscale-изображения!!Image: only grayscale images are supported"},
    {"er_image_value_ge_zero",u"Image: значение должно быть >= 0!!Image: value must be >= 0"},
    {"er_image_value_le_255",u"Image: значение должно быть <= 255!!Image: value must be <= 255"},
};
inline std::optional<std::u16string_view> ml_message(std::string_view name){for(const auto& item:ml_messages)if(item.name==name)return item.text;return {};}
}
