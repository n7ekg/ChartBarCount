#include "sierrachart.h"

SCDLLName("Chart Bar Count")

SCSFExport scsf_ChartBarCount(SCStudyInterfaceRef sc)
{
    SCInputRef InHorizontalPosition = sc.Input[0];
    SCInputRef InVerticalPosition = sc.Input[1];
    SCInputRef InFontSize = sc.Input[2];
    SCInputRef InBold = sc.Input[3];
    SCInputRef InShowTimes = sc.Input[4];
    SCInputRef InTextColor = sc.Input[5];

    if (sc.SetDefaults)
    {
        sc.GraphName = "Chart Bar Count";
        sc.StudyDescription =
            "Lightweight on-chart text label showing total bars, completed bars, "
            "and first/last bar date-times. Updates automatically as the chart changes.";

        sc.AutoLoop = 0;
        sc.GraphRegion = 0;
        sc.UpdateAlways = 1;

        InHorizontalPosition.Name = "Horizontal Position (Relative 0-150)";
        InHorizontalPosition.SetInt(3);
        InHorizontalPosition.SetIntLimits(0, 150);

        InVerticalPosition.Name = "Vertical Position (Relative 0-100)";
        InVerticalPosition.SetInt(96);
        InVerticalPosition.SetIntLimits(0, 100);

        InFontSize.Name = "Font Size";
        InFontSize.SetInt(10);
        InFontSize.SetIntLimits(6, 30);

        InBold.Name = "Bold Text";
        InBold.SetYesNo(1);

        InShowTimes.Name = "Show Times With Dates";
        InShowTimes.SetYesNo(0);

        InTextColor.Name = "Text Color";
        InTextColor.SetColor(RGB(255, 255, 255));

        return;
    }

    int& DrawingLineNumber = sc.GetPersistentInt(1);
    int& PriorTotalBars = sc.GetPersistentInt(2);

    SCDateTime& PriorFirstDateTime = sc.GetPersistentSCDateTime(1);
    SCDateTime& PriorLastDateTime = sc.GetPersistentSCDateTime(2);

    if (sc.LastCallToFunction)
    {
        if (DrawingLineNumber != 0)
        {
            sc.DeleteACSChartDrawing(
                sc.ChartNumber,
                TOOL_DELETE_CHARTDRAWING,
                DrawingLineNumber);
            DrawingLineNumber = 0;
        }
        return;
    }

    const int TotalBars = sc.ArraySize;

    if (TotalBars <= 0)
        return;

    // The last chart bar is the current/possibly-forming bar.
    // For variable-length charts such as Flex Renko, all preceding bars are completed.
    const int CompletedBars = TotalBars > 0 ? TotalBars - 1 : 0;

    const SCDateTime FirstDateTime = sc.BaseDateTimeIn[0];
    const SCDateTime LastDateTime = sc.BaseDateTimeIn[TotalBars - 1];

    const bool NeedsUpdate =
        DrawingLineNumber == 0
        || TotalBars != PriorTotalBars
        || FirstDateTime != PriorFirstDateTime
        || LastDateTime != PriorLastDateTime
        || sc.IsFullRecalculation;

    if (!NeedsUpdate)
        return;

    SCString FirstText;
    SCString LastText;

    if (InShowTimes.GetYesNo())
    {
        FirstText = sc.DateTimeToString(
            FirstDateTime,
            FLAG_DT_COMPLETE_DATETIME_MS);

        LastText = sc.DateTimeToString(
            LastDateTime,
            FLAG_DT_COMPLETE_DATETIME_MS);
    }
    else
    {
        FirstText = sc.DateTimeToString(
            FirstDateTime,
            FLAG_DT_COMPLETE_DATE);

        LastText = sc.DateTimeToString(
            LastDateTime,
            FLAG_DT_COMPLETE_DATE);
    }

    SCString Label;
    Label.Format(
        "Bars: %d total | %d completed\nFirst: %s | Last: %s",
        TotalBars,
        CompletedBars,
        FirstText.GetChars(),
        LastText.GetChars());

    s_UseTool Tool;
    Tool.Clear();

    Tool.ChartNumber = sc.ChartNumber;
    Tool.DrawingType = DRAWING_TEXT;
    Tool.Region = 0;

    // Relative placement keeps the label fixed on-screen rather than tied to a bar/price.
    Tool.UseRelativeVerticalValues = 1;
    Tool.BeginDateTime = InHorizontalPosition.GetInt();
    Tool.BeginValue = static_cast<float>(InVerticalPosition.GetInt());

    Tool.FontSize = InFontSize.GetInt();
    Tool.FontBold = InBold.GetYesNo();
    Tool.Color = InTextColor.GetColor();
    Tool.Text = Label;
    Tool.TextAlignment = DT_LEFT | DT_TOP;

    if (DrawingLineNumber != 0)
    {
        Tool.LineNumber = DrawingLineNumber;
        Tool.AddMethod = UTAM_ADD_OR_ADJUST;
    }
    else
    {
        Tool.AddMethod = UTAM_ADD_ALWAYS;
    }

    if (sc.UseTool(Tool) != 0 && DrawingLineNumber == 0)
        DrawingLineNumber = Tool.LineNumber;

    PriorTotalBars = TotalBars;
    PriorFirstDateTime = FirstDateTime;
    PriorLastDateTime = LastDateTime;
}
