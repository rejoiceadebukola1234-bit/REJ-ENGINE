import pygame
import sys

pygame.init()

screen = pygame.display.set_mode((800, 500))
pygame.display.set_caption("REJ ENGINE")

font = pygame.font.SysFont("sans", 36)
small = pygame.font.SysFont("sans", 20)

running = True

while running:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running = False
        if event.type == pygame.KEYDOWN:
            if event.key == pygame.K_ESCAPE:
                running = False

    screen.fill((10, 10, 10))

    title = font.render("REJ ENGINE", True, (255, 255, 255))
    subtitle = small.render(
        "Graphics system successfully initialized",
        True, (0, 200, 150)
    )

    screen.blit(title, (40, 180))
    screen.blit(subtitle, (40, 240))

    pygame.display.flip()

pygame.quit()
sys.exit()
