#include "metrics_centroid_binding.hpp"
#include "native_class_builder.hpp"
#include <limits>

namespace abc {
std::map<std::string, std::size_t>
make_metrics_centroid_binding(hir::Module& module, MetricsCentroidTypes types, SourceLocation at) {
    if (module.routines.size() + 2 > 256 || module.locals.size() + 65 > 4096)
        throw Error("E_LIMIT", at, "Centroid metric helper limit exceeded",
                    "Превышен лимит помощников центроидных метрик");
    NativeClassBuilder b{module, at, types.matrix, types.data, Type::invalid, 0, 0};
    b.prefix = "metrics.centroids";
    using Expr = NativeExpr;
    using Statements = std::vector<hir::Stmt>;
    const auto args = [](auto... items) {
        std::vector<Expr> out;
        (out.push_back(std::move(items)), ...);
        return out;
    };
    const auto list = [](auto... items) {
        Statements out;
        (out.push_back(std::move(items)), ...);
        return out;
    };
    const auto block = [&](Statements statements) {
        hir::Stmt out;
        out.location = at;
        out.statements = std::move(statements);
        return out;
    };
    const auto when = [&](Expr condition, Statements body) {
        hir::Stmt out;
        out.kind = hir::StmtKind::conditional;
        out.location = at;
        out.expression = std::move(condition);
        out.body = std::make_unique<hir::Stmt>(block(std::move(body)));
        return out;
    };
    const auto loop = [&](std::size_t index, Expr end, Statements body) {
        body.push_back(b.assign(b.read(index), b.binary("+", b.read(index), b.integer(1), Type::integer)));
        return block(
            list(b.assign(b.read(index), b.integer(0)), b.loop(index, std::move(end), std::move(body))));
    };
    const auto number = [&](double value) {
        return b.literal(Type::real, value);
    };
    const auto real = [&](Expr value) {
        auto out = b.node(hir::ExprKind::convert, Type::real);
        out->left = std::move(value);
        return out;
    };
    const auto item = [&](std::size_t array, Expr index, Type type) {
        auto out = b.index(b.read(array), std::move(index));
        out->type = type;
        return out;
    };
    const auto cell = [&](std::size_t matrix, Expr row, Expr column) {
        auto out = b.index(b.data(matrix), std::move(row));
        out->arguments = args(std::move(column));
        return out;
    };
    const auto allocated = [&](Type type, Expr count) {
        auto out = b.node(hir::ExprKind::array_new, type);
        out->arguments = args(std::move(count));
        return out;
    };
    std::map<std::string, std::size_t> result;
    for (bool davies : {false, true}) {
        const std::string name = davies ? "daviesbouldinscore" : "calinskiharabaszscore";
        auto routine = b.routine(name, Type::real, {{types.matrix, "X"}, {types.indices, "labels"}}, false);
        const auto x = routine.signature.parameters[0].local, labels = routine.signature.parameters[1].local;
        const auto n = b.local(routine, Type::integer), p = b.local(routine, Type::integer),
                   classes = b.local(routine, types.indices), ids = b.local(routine, types.indices),
                   sizes = b.local(routine, types.indices), k = b.local(routine, Type::integer),
                   centers = b.local(routine, types.matrix), i = b.local(routine, Type::integer),
                   j = b.local(routine, Type::integer), c = b.local(routine, Type::integer),
                   feature = b.local(routine, Type::integer);
        const auto value = b.local(routine, Type::real), difference = b.local(routine, Type::real),
                   distance = b.local(routine, Type::real);
        const auto id = [&](Expr index) {
            return item(ids, std::move(index), Type::integer);
        };
        const auto size = [&](Expr index) {
            return item(sizes, std::move(index), Type::integer);
        };
        const auto finite_reads = [&](Statements tail) {
            Statements reads;
            reads.push_back(b.assign(b.read(value), cell(x, b.read(i), b.read(j))));
            reads.push_back(
                b.call(b.builtin("$metrics_finite", args(b.read(value), b.integer(4), b.read(i)))));
            for (auto& statement : tail)
                reads.push_back(std::move(statement));
            return loop(i, b.read(n), list(loop(j, b.read(p), std::move(reads))));
        };
        routine.body.statements.push_back(
            when(b.binary("=", b.read(x), b.node(hir::ExprKind::default_value, types.matrix), Type::boolean),
                 list(b.call(b.builtin("$metrics_nil", args(b.integer(4)))))));
        routine.body.statements.push_back(when(
            b.binary("=", b.read(labels), b.node(hir::ExprKind::default_value, types.indices), Type::boolean),
            list(b.call(b.builtin("$metrics_nil", args(b.integer(5)))))));
        for (int axis = 0; axis < 2; ++axis) {
            auto length = b.node(hir::ExprKind::array_query, Type::integer);
            length->left = b.data(x);
            length->right = b.integer(axis);
            length->local = static_cast<unsigned>(ArrayQuery::length);
            routine.body.statements.push_back(b.assign(b.read(axis ? p : n), std::move(length)));
        }
        if (!davies)
            routine.body.statements.push_back(
                when(b.binary("=", b.read(n), b.integer(0), Type::boolean),
                     list(b.call(b.builtin("$metrics_empty", args(b.text(u"CalinskiHarabaszScore")))))));
        routine.body.statements.push_back(
            b.call(b.builtin("$ml_vector_lengths", args(b.length(b.read(labels)), b.read(n)))));
        if (davies)
            routine.body.statements.push_back(finite_reads({}));
        auto encoded = b.node(hir::ExprKind::array_operation, types.indices);
        encoded->operation_type = types.indices;
        encoded->local = static_cast<unsigned>(ArrayOperation::ml_encode_labels_int);
        encoded->arguments = args(b.read(labels), b.read(classes));
        routine.body.statements.push_back(b.assign(b.read(ids), std::move(encoded)));
        routine.body.statements.push_back(b.assign(b.read(k), b.length(b.read(classes))));
        routine.body.statements.push_back(b.assign(b.read(sizes), allocated(types.indices, b.read(k))));
        routine.body.statements.push_back(
            loop(i, b.read(n),
                 list(b.assign(size(id(b.read(i))),
                               b.binary("+", size(id(b.read(i))), b.integer(1), Type::integer)))));
        routine.body.statements.push_back(when(b.binary("<", b.read(k), b.integer(2), Type::boolean),
                                               list(b.call(b.builtin("$metrics_ch_clusters")))));
        std::optional<std::size_t> global;
        if (!davies) {
            routine.body.statements.push_back(when(b.binary(">=", b.read(k), b.read(n), Type::boolean),
                                                   list(b.call(b.builtin("$metrics_ch_n")))));
            global = b.local(routine, types.reals);
            routine.body.statements.push_back(b.assign(b.read(*global), allocated(types.reals, b.read(p))));
            routine.body.statements.push_back(finite_reads(list(
                b.assign(item(*global, b.read(j), Type::real),
                         b.binary("+", item(*global, b.read(j), Type::real), b.read(value), Type::real)))));
            routine.body.statements.push_back(
                loop(j, b.read(p),
                     list(b.assign(
                         item(*global, b.read(j), Type::real),
                         b.binary("/", item(*global, b.read(j), Type::real), real(b.read(n)), Type::real)))));
        }
        auto created = b.node(hir::ExprKind::class_construct, types.matrix);
        created->local = types.matrix_constructor;
        created->arguments = args(b.read(k), b.read(p));
        routine.body.statements.push_back(b.assign(b.read(centers), std::move(created)));
        routine.body.statements.push_back(
            loop(i, b.read(n),
                 list(b.assign(b.read(c), id(b.read(i))),
                      loop(j, b.read(p),
                           list(b.assign(cell(centers, b.read(c), b.read(j)),
                                         b.binary("+", cell(centers, b.read(c), b.read(j)),
                                                  cell(x, b.read(i), b.read(j)), Type::real)))))));
        routine.body.statements.push_back(
            loop(c, b.read(k),
                 list(loop(j, b.read(p),
                           list(b.assign(cell(centers, b.read(c), b.read(j)),
                                         b.binary("/", cell(centers, b.read(c), b.read(j)),
                                                  real(size(b.read(c))), Type::real)))))));
        const auto point_distance = [&] {
            return loop(
                j, b.read(p),
                list(b.assign(b.read(difference), b.binary("-", cell(x, b.read(i), b.read(j)),
                                                           cell(centers, b.read(c), b.read(j)), Type::real)),
                     b.assign(b.read(distance),
                              b.binary("+", b.read(distance),
                                       b.binary("*", b.read(difference), b.read(difference), Type::real),
                                       Type::real))));
        };
        if (!davies) {
            const auto within = b.local(routine, Type::real), between = b.local(routine, Type::real),
                       score = b.local(routine, Type::real);
            routine.body.statements.push_back(b.assign(b.read(within), number(0)));
            routine.body.statements.push_back(loop(
                i, b.read(n),
                list(b.assign(b.read(c), id(b.read(i))), b.assign(b.read(distance), number(0)),
                     point_distance(),
                     b.assign(b.read(within), b.binary("+", b.read(within), b.read(distance), Type::real)))));
            routine.body.statements.push_back(b.assign(b.read(between), number(0)));
            routine.body.statements.push_back(loop(
                c, b.read(k),
                list(b.assign(b.read(distance), number(0)),
                     loop(j, b.read(p),
                          list(b.assign(b.read(difference),
                                        b.binary("-", cell(centers, b.read(c), b.read(j)),
                                                 item(*global, b.read(j), Type::real), Type::real)),
                               b.assign(b.read(distance), b.binary("+", b.read(distance),
                                                                   b.binary("*", b.read(difference),
                                                                            b.read(difference), Type::real),
                                                                   Type::real)))),
                     b.assign(b.read(between),
                              b.binary("+", b.read(between),
                                       b.binary("*", real(size(b.read(c))), b.read(distance), Type::real),
                                       Type::real)))));
            routine.body.statements.push_back(
                when(b.binary("=", b.read(within), number(0), Type::boolean),
                     list(b.returned(number(std::numeric_limits<double>::infinity())))));
            routine.body.statements.push_back(b.assign(
                b.read(score),
                b.binary("/",
                         b.binary("/", b.read(between),
                                  real(b.binary("-", b.read(k), b.integer(1), Type::integer)), Type::real),
                         b.binary("/", b.read(within),
                                  real(b.binary("-", b.read(n), b.read(k), Type::integer)), Type::real),
                         Type::real)));
            auto invalid =
                b.binary("or", b.binary("<>", b.read(score), b.read(score), Type::boolean),
                         b.binary("or",
                                  b.binary("=", b.read(score),
                                           number(std::numeric_limits<double>::infinity()), Type::boolean),
                                  b.binary("=", b.read(score),
                                           number(-std::numeric_limits<double>::infinity()), Type::boolean),
                                  Type::boolean),
                         Type::boolean);
            routine.body.statements.push_back(
                when(std::move(invalid), list(b.call(b.builtin("$metrics_ch_result")))));
            routine.body.statements.push_back(b.returned(b.read(score)));
        } else {
            const auto scatter = b.local(routine, types.reals), total = b.local(routine, Type::real),
                       maximum = b.local(routine, Type::real), ratio = b.local(routine, Type::real);
            const auto s = [&](Expr index) {
                return item(scatter, std::move(index), Type::real);
            };
            routine.body.statements.push_back(b.assign(b.read(scatter), allocated(types.reals, b.read(k))));
            routine.body.statements.push_back(
                loop(i, b.read(n),
                     list(b.assign(b.read(c), id(b.read(i))), b.assign(b.read(distance), number(0)),
                          point_distance(),
                          b.assign(s(b.read(c)),
                                   b.binary("+", s(b.read(c)), b.builtin("sqrt", args(b.read(distance))),
                                            Type::real)))));
            routine.body.statements.push_back(
                loop(c, b.read(k),
                     list(b.assign(s(b.read(c)),
                                   b.binary("/", s(b.read(c)), real(size(b.read(c))), Type::real)))));
            routine.body.statements.push_back(b.assign(b.read(total), number(0)));
            Statements compared;
            compared.push_back(b.assign(b.read(distance), number(0)));
            compared.push_back(
                loop(feature, b.read(p),
                     list(b.assign(b.read(difference),
                                   b.binary("-", cell(centers, b.read(i), b.read(feature)),
                                            cell(centers, b.read(j), b.read(feature)), Type::real)),
                          b.assign(b.read(distance),
                                   b.binary("+", b.read(distance),
                                            b.binary("*", b.read(difference), b.read(difference), Type::real),
                                            Type::real)))));
            compared.push_back(b.assign(b.read(distance), b.builtin("sqrt", args(b.read(distance)))));
            compared.push_back(when(b.binary("=", b.read(distance), number(0), Type::boolean),
                                    list(b.returned(number(std::numeric_limits<double>::infinity())))));
            compared.push_back(
                b.assign(b.read(ratio), b.binary("/", b.binary("+", s(b.read(i)), s(b.read(j)), Type::real),
                                                 b.read(distance), Type::real)));
            compared.push_back(when(b.binary(">", b.read(ratio), b.read(maximum), Type::boolean),
                                    list(b.assign(b.read(maximum), b.read(ratio)))));
            routine.body.statements.push_back(loop(
                i, b.read(k),
                list(b.assign(b.read(maximum), number(0)),
                     loop(j, b.read(k),
                          list(when(b.binary("<>", b.read(i), b.read(j), Type::boolean),
                                    std::move(compared)))),
                     b.assign(b.read(total), b.binary("+", b.read(total), b.read(maximum), Type::real)))));
            routine.body.statements.push_back(
                b.returned(b.binary("/", b.read(total), real(b.read(k)), Type::real)));
        }
        result[name] = b.add(std::move(routine));
    }
    return result;
}
} // namespace abc
