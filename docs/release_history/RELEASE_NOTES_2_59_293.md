# 2.59.293 — roof edge visibility

The roof anchor was extended beyond ordinary tile visibility, but its owned backing tiles were not. This release keeps roof-owned ceiling underlay tiles alive in the same extended roof range, without drawing distant floors or props. The change targets black ceiling rectangles at culling boundaries; visual success requires a Windows A/B test.
