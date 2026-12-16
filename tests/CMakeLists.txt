# Unit tests (QtTest). Desktop only; run with `ctest --test-dir build-check`.
find_package(Qt6 QUIET COMPONENTS Test Concurrent Gui Widgets Network)
if(NOT Qt6Test_FOUND)
    message(STATUS "Qt6::Test not found - skipping unit tests")
    return()
endif()

# Core / note JSON roundtrips (lean — no tool scene stack).
add_executable(blop_tests
    tst_core.cpp
    "${CMAKE_SOURCE_DIR}/src/core/notemanager.cpp"
    "${CMAKE_SOURCE_DIR}/src/util/atomicfile.cpp"
    "${CMAKE_SOURCE_DIR}/tools/math/MathExpressionParser.cpp"
)
set_target_properties(blop_tests PROPERTIES AUTOMOC ON WIN32_EXECUTABLE OFF)
target_include_directories(blop_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src/core"
    "${CMAKE_SOURCE_DIR}/src/util"
    "${CMAKE_SOURCE_DIR}/tools/math"
)
target_link_libraries(blop_tests PRIVATE Qt6::Test Qt6::Core Qt6::Gui Qt6::Concurrent)
add_test(NAME blop_tests COMMAND blop_tests)

# Tool scene tests (pen/lasso/eraser/ruler/shape/dimension + PageItem grid).
# ShapeTool pulls GraphCanvasItem → math helpers; theme stack for PageItem/Ruler.
if(Qt6Widgets_FOUND)
  add_executable(blop_tool_tests
      tst_tools.cpp
      "${CMAKE_SOURCE_DIR}/tools/ToolManager.cpp"
      "${CMAKE_SOURCE_DIR}/tools/GraphCanvasItem.cpp"
      "${CMAKE_SOURCE_DIR}/tools/GraphFormulaZone.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/MathExpressionParser.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/NumericAnalysis.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/MathEvaluator.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/LatexToBlopConverter.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/MathInkRecognizer.cpp"
      "${CMAKE_SOURCE_DIR}/tools/math/MathInkRecognitionService.cpp"
      "${CMAKE_SOURCE_DIR}/src/core/UIStyles.cpp"
      "${CMAKE_SOURCE_DIR}/src/ui/blop_theme.cpp"
      "${CMAKE_SOURCE_DIR}/src/ui/blopstyle.cpp"
      "${CMAKE_SOURCE_DIR}/src/util/uiscale.cpp"
      # Header-only Q_OBJECT classes — list so AUTOMOC emits moc_*.
      "${CMAKE_SOURCE_DIR}/tools/AbstractTool.h"
      "${CMAKE_SOURCE_DIR}/tools/AbstractStrokeTool.h"
      "${CMAKE_SOURCE_DIR}/tools/WritingTools.h"
      "${CMAKE_SOURCE_DIR}/tools/EraserTool.h"
      "${CMAKE_SOURCE_DIR}/tools/LassoTool.h"
      "${CMAKE_SOURCE_DIR}/tools/RulerTool.h"
      "${CMAKE_SOURCE_DIR}/tools/RulerItem.h"
      "${CMAKE_SOURCE_DIR}/tools/ShapeTool.h"
      "${CMAKE_SOURCE_DIR}/tools/DimensionTool.h"
      "${CMAKE_SOURCE_DIR}/tools/StrokeItem.h"
      "${CMAKE_SOURCE_DIR}/tools/ToolManager.h"
      "${CMAKE_SOURCE_DIR}/tools/GraphCanvasItem.h"
      "${CMAKE_SOURCE_DIR}/tools/GraphFormulaZone.h"
      "${CMAKE_SOURCE_DIR}/tools/math/MathInkRecognitionService.h"
  )
  set_target_properties(blop_tool_tests PROPERTIES AUTOMOC ON WIN32_EXECUTABLE OFF)
  target_include_directories(blop_tool_tests PRIVATE
      "${CMAKE_SOURCE_DIR}"
      "${CMAKE_SOURCE_DIR}/src/core"
      "${CMAKE_SOURCE_DIR}/src/ui"
      "${CMAKE_SOURCE_DIR}/src/util"
      "${CMAKE_SOURCE_DIR}/tools"
      "${CMAKE_SOURCE_DIR}/tools/math"
  )
  target_link_libraries(blop_tool_tests PRIVATE
      Qt6::Test Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Concurrent Qt6::Network
  )
  add_test(NAME blop_tool_tests COMMAND blop_tool_tests)
endif()
