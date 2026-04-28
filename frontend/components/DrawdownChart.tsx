'use client';

import React, { useEffect, useRef } from 'react';
import { createChart, ColorType, ISeriesApi, AreaData, Time, AreaSeries } from 'lightweight-charts';

interface DrawdownChartProps {
  data: { time: string; value: number }[];
  height?: number;
}

export default function DrawdownChart({ data, height = 300 }: DrawdownChartProps) {
  const chartContainerRef = useRef<HTMLDivElement>(null);
  const chartRef = useRef<any>(null);
  const seriesRef = useRef<ISeriesApi<'Area'>>(null);
  const disposedRef = useRef(false);

  useEffect(() => {
    if (!chartContainerRef.current) return;

    disposedRef.current = false;

    const chart = createChart(chartContainerRef.current, {
      layout: {
        background: { type: ColorType.Solid, color: 'transparent' },
        textColor: '#636363',
        fontSize: 10,
        fontFamily: 'Inter, system-ui, sans-serif',
      },
      grid: {
        vertLines: { color: 'rgba(255, 255, 255, 0.03)' },
        horzLines: { color: 'rgba(255, 255, 255, 0.03)' },
      },
      rightPriceScale: {
        borderVisible: false,
        scaleMargins: { top: 0.1, bottom: 0.1 },
      },
      timeScale: {
        borderVisible: false,
        fixLeftEdge: true,
        fixRightEdge: true,
      },
      handleScroll: false,
      handleScale: false,
    });

    const series = chart.addSeries(AreaSeries, {
      lineColor: '#ef4444',
      topColor: 'rgba(239, 68, 68, 0.1)',
      bottomColor: 'rgba(239, 68, 68, 0.0)',
      lineWidth: 2,
      priceFormat: {
        type: 'custom',
        formatter: (price: number) => price.toFixed(2) + '%',
      },
    });

    // Calculate drawdown data
    let peak = -Infinity;
    const drawdownData: AreaData<Time>[] = data.map(item => {
      if (item.value > peak) peak = item.value;
      const dd = ((item.value / peak) - 1) * 100;
      return {
        time: item.time as Time,
        value: dd,
      };
    });

    series.setData(drawdownData);
    chart.timeScale().fitContent();

    chartRef.current = chart;
    seriesRef.current = series;

    const resizeObserver = new ResizeObserver(entries => {
      if (disposedRef.current || entries.length === 0 || !chartContainerRef.current) return;
      try {
        const { width } = entries[0].contentRect;
        if (width > 0) chart.applyOptions({ width });
      } catch { /* chart already disposed */ }
    });

    if (chartContainerRef.current) resizeObserver.observe(chartContainerRef.current);

    return () => {
      disposedRef.current = true;
      resizeObserver.disconnect();
      chartRef.current = null;
      seriesRef.current = null;
      try { chart.remove(); } catch { /* already disposed */ }
    };
  }, [data]);

  return <div ref={chartContainerRef} className="w-full" style={{ height: `${height}px` }} />;
}
