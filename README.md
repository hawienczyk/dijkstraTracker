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
\operatorname{hav}(\theta) &= \sin^2\left(\frac{\theta}{2}\right) = \frac{1 - \cos(\theta)}{2} \\
a &= \operatorname{hav}(\Delta\varphi) + \cos(\varphi_1)\cos(\varphi_2)\operatorname{hav}(\Delta\lambda) \\
d &= 2r \arcsin\left(\min\left(1, \sqrt{a}\right)\right) = r \operatorname{hav}^{-1}(a)
\end{aligned}
$$

$d$ - odlgeglosc miedzy dwoma punktami na powierzchni sfery
$r$ - promien sfery (dla ziemi srednio $r \approx 6371\text{ km}$)
$`\varphi_1, \varphi_2`$ - szerokosc geograficzna punktu 1 oraz punktu 2 (w radianach)
$`\Delta\varphi = \varphi_2 - \varphi_1`$ - rozncia szerokosci geograficznych (w radianach)
$`\Delta\lambda = \lambda_2 - \lambda_1`$ - rozncia dlugsoci geograficznych (w radianach)

