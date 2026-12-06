kwarenda:
```sql
[out:json][timeout:120];

//szczyty i przelecze
(
  node["natural"="peak"]["name"]({{bbox}});
  way["natural"="peak"]["name"]({{bbox}});
  relation["natural"="peak"]["name"]({{bbox}});
);
out center tags;

(
  node["natural"="saddle"]({{bbox}});
  node["mountain_pass"="yes"]({{bbox}});
);
out tags;


//trasy
relation["route"="hiking"]({{bbox}});
out geom;

//drogi w trasach
relation["route"="hiking"]({{bbox}})->.routes;
way(r.routes);
out body;

//wezly drog
node(w);
out skel qt;
```



haversine

$$
\begin{aligned}
\text{hav}(\theta) &= \sin^2\left(\frac{\theta}{2}\right) = \frac{1-\cos(\theta)}{2} \\
dlat &= (lat_2-lat_1)\cdot\frac{\pi}{180} \\
dlon &= (lon_2-lon_1)\cdot\frac{\pi}{180} \\
a &= \sin^2\left(\frac{dlat}{2}\right) + \cos\left(lat_1\cdot\frac{\pi}{180}\right)\cos\left(lat_2\cdot\frac{\pi}{180}\right)\sin^2\left(\frac{dlon}{2}\right) \\
d &= 2r\cdot\text{atan2}\left(\sqrt{a},\sqrt{1-a}\right)
\end{aligned}
$$

`d` - odlgeglosc miedzy dwoma punktami na powierzchni sfery

`r` - promien sfery (dla ziemi srednio `r≈6371000 m`)

`lat1, lat2` - szerokosc geograficzna punktu 1 oraz punktu 2 (w stopniach)

`lon1, lon2` - dlugosc geograficzna punktu 1 oraz punktu 2 (w stopniach)

`dlat` - rozncia szerokosci geograficznych (w radianach)

`dlon` - rozncia dlugsoci geograficznych (w radianach)

`a` - wartosc posrednia wykorzystywana do obliczenia odleglosci
