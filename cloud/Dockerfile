FROM golang:1.24-alpine AS build
WORKDIR /src
COPY go.mod go.sum* ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -o /movet-cloud ./cmd/movet-cloud

FROM alpine:3.21
COPY --from=build /movet-cloud /usr/local/bin/movet-cloud
EXPOSE 8080
ENTRYPOINT ["/movet-cloud"]
