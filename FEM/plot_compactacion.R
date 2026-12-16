args <- commandArgs(trailingOnly = TRUE)
powder.path <- if (length(args) >= 1) args[[1]] else "FEM/campo_densidad_polvo.csv"
wc.path <- if (length(args) >= 2) args[[2]] else "FEM/resultados_compactacion.csv"
d2.path <- if (length(args) >= 3) args[[3]] else "FEM/resultados_zuncho.csv"
output <- if (length(args) >= 4) args[[4]] else "img/Compactacion_axisimetrica.png"
powder <- read.csv(powder.path)
wc <- read.csv(wc.path)
d2 <- read.csv(d2.path)

draw.map <- function(data, value, title, palette, show.depth = FALSE) {
  x <- sort(unique(data$radius_mm))
  y <- sort(unique(data$depth_mm))
  z <- matrix(data[[value]], nrow = length(x), ncol = length(y))
  limits <- range(z)
  colors <- hcl.colors(50, palette, rev = palette == "YlOrRd")
  par(mar = c(4.4, 4.3, 3.4, 0.3))
  depth.label <- if (show.depth) {
    "Profundidad desde el punzon superior (mm)"
  } else {
    ""
  }
  image(x, y, z, col = colors, zlim = limits, ylim = rev(range(y)),
        xlab = "Radio (mm)", ylab = depth.label,
        main = title, cex.main = 1.05, cex.lab = 0.95, cex.axis = 0.85)
  contour(x, y, z, add = TRUE, drawlabels = FALSE, nlevels = 7,
          col = "#333333")
  box()
  par(mar = c(4.4, 0.3, 3.4, 2.6))
  plot.new()
  plot.window(xlim = c(0, 1), ylim = limits)
  n <- length(colors)
  for (i in seq_len(n)) {
    rect(0.1, limits[1] + (i - 1) * diff(limits) / n,
         0.45, limits[1] + i * diff(limits) / n,
         col = colors[i], border = NA)
  }
  axis(4, las = 1, cex.axis = 0.8)
  box()
}

png(output, width = 2100, height = 850, res = 150)
layout(matrix(1:6, nrow = 1), widths = c(5, 1.3, 5, 1.3, 5, 1.3))
par(family = "sans", cex = 1)
draw.map(powder, "density", "Densidad estimada del polvo", "Viridis",
         show.depth = TRUE)
draw.map(wc, "von_mises_MPa", "von Mises: matriz WC", "YlOrRd")
draw.map(d2, "von_mises_MPa", "von Mises: zuncho D2", "YlOrRd",
         show.depth = FALSE)
dev.off()
